"""Development TCP/UDP server for the Networked 2D Game Engine.

TCP protocol: little-endian uint32 payload length, then UTF-8 JSON object.
Expected login payload: {"type":"login","username":"...","password":"..."}.
UDP protocol: little-endian uint32 player_id + float32 x + float32 y (12 bytes).

This is a development server, not production authentication. Passwords are never
logged; replace the demo login handler with a real identity provider before deployment.
"""
from __future__ import annotations

import argparse
import json
import logging
import math
import socket
import struct
import threading
from dataclasses import dataclass
from typing import Callable

LOGGER = logging.getLogger("game-server")
DEFAULT_HOST = "127.0.0.1"
DEFAULT_TCP_PORT = 4444
DEFAULT_UDP_PORT = 4445
MAX_PACKET_SIZE = 64 * 1024
POSITION_PACKET = struct.Struct("<Iff")
FRAME_LENGTH = struct.Struct("<I")


class ProtocolError(ValueError):
    """Raised when a client sends malformed or unsupported data."""


def receive_exact(sock: socket.socket, size: int) -> bytes | None:
    """Read exactly size bytes; return None only on orderly EOF before any data."""
    if size < 0:
        raise ValueError("size must not be negative")
    chunks = bytearray()
    while len(chunks) < size:
        chunk = sock.recv(size - len(chunks))
        if not chunk:
            if not chunks:
                return None
            raise ProtocolError("connection closed in the middle of a packet")
        chunks.extend(chunk)
    return bytes(chunks)


def encode_frame(payload: bytes) -> bytes:
    if len(payload) > MAX_PACKET_SIZE:
        raise ProtocolError("packet exceeds configured maximum")
    return FRAME_LENGTH.pack(len(payload)) + payload


def receive_frame(sock: socket.socket) -> bytes | None:
    header = receive_exact(sock, FRAME_LENGTH.size)
    if header is None:
        return None
    (size,) = FRAME_LENGTH.unpack(header)
    if size == 0 or size > MAX_PACKET_SIZE:
        raise ProtocolError(f"invalid packet size: {size}")
    payload = receive_exact(sock, size)
    if payload is None:
        raise ProtocolError("missing packet payload")
    return payload


def decode_login(payload: bytes) -> tuple[str, str]:
    # Current C++ client sends two little-endian length-prefixed UTF-8 strings.
    # JSON is also accepted for future clients and easier external testing.
    try:
        message = json.loads(payload.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        message = None
    if isinstance(message, dict) and message.get("type") == "login":
        username, password = message.get("username"), message.get("password")
    else:
        if len(payload) < 8:
            raise ProtocolError("login payload is too short")
        name_size = struct.unpack_from("<I", payload, 0)[0]
        name_end = 4 + name_size
        if name_size == 0 or name_end + 4 > len(payload):
            raise ProtocolError("invalid username length")
        password_size = struct.unpack_from("<I", payload, name_end)[0]
        password_start = name_end + 4
        if password_size == 0 or password_start + password_size != len(payload):
            raise ProtocolError("invalid password length")
        try:
            username = payload[4:name_end].decode("utf-8")
            password = payload[password_start:].decode("utf-8")
        except UnicodeDecodeError as exc:
            raise ProtocolError("credentials must be UTF-8") from exc
    if not isinstance(username, str) or not 1 <= len(username) <= 31:
        raise ProtocolError("username must contain 1-31 characters")
    if not isinstance(password, str) or not 1 <= len(password) <= 128:
        raise ProtocolError("password must contain 1-128 characters")
    return username, password


def decode_position(packet: bytes) -> tuple[int, float, float]:
    if len(packet) != POSITION_PACKET.size:
        raise ProtocolError(f"position packet must be {POSITION_PACKET.size} bytes")
    player_id, x, y = POSITION_PACKET.unpack(packet)
    if not math.isfinite(x) or not math.isfinite(y):
        raise ProtocolError("position coordinates must be finite")
    return player_id, x, y


@dataclass
class ServerConfig:
    host: str = DEFAULT_HOST
    tcp_port: int = DEFAULT_TCP_PORT
    udp_port: int = DEFAULT_UDP_PORT


class GameServer:
    def __init__(self, config: ServerConfig | None = None,
                 authenticate: Callable[[str, str], bool] | None = None):
        self.config = config or ServerConfig()
        self.authenticate = authenticate or (lambda username, password: bool(username and password))
        self._stop = threading.Event()
        self._threads: list[threading.Thread] = []
        self._sockets: list[socket.socket] = []
        self._clients: set[socket.socket] = set()
        self._clients_lock = threading.Lock()

    def start(self) -> None:
        tcp = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        for sock in (tcp, udp):
            sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        tcp.bind((self.config.host, self.config.tcp_port))
        udp.bind((self.config.host, self.config.udp_port))
        tcp.listen()
        tcp.settimeout(0.5)
        udp.settimeout(0.5)
        self._sockets = [tcp, udp]
        self._threads = [
            threading.Thread(target=self._accept_loop, args=(tcp,), name="tcp-accept", daemon=True),
            threading.Thread(target=self._udp_loop, args=(udp,), name="udp-receiver", daemon=True),
        ]
        for thread in self._threads:
            thread.start()
        LOGGER.info("TCP listening on %s:%d", *tcp.getsockname())
        LOGGER.info("UDP listening on %s:%d", *udp.getsockname())

    def _accept_loop(self, listener: socket.socket) -> None:
        while not self._stop.is_set():
            try:
                conn, address = listener.accept()
            except socket.timeout:
                continue
            except OSError:
                break
            with self._clients_lock:
                self._clients.add(conn)
            threading.Thread(target=self._client_loop, args=(conn, address),
                             name=f"client-{address[0]}:{address[1]}", daemon=True).start()

    def _client_loop(self, conn: socket.socket, address) -> None:
        try:
            conn.settimeout(10.0)
            while not self._stop.is_set():
                payload = receive_frame(conn)
                if payload is None:
                    break
                username, password = decode_login(payload)
                accepted = bool(self.authenticate(username, password))
                response = json.dumps(
                    {"type": "login_result", "accepted": accepted},
                    separators=(",", ":")
                ).encode("utf-8")
                conn.sendall(encode_frame(response))
                LOGGER.info("Login %s for %s", "accepted" if accepted else "rejected", address)
        except (OSError, ProtocolError) as exc:
            LOGGER.warning("Client %s disconnected: %s", address, exc)
        finally:
            with self._clients_lock:
                self._clients.discard(conn)
            conn.close()

    def _udp_loop(self, sock: socket.socket) -> None:
        while not self._stop.is_set():
            try:
                packet, address = sock.recvfrom(2048)
            except socket.timeout:
                continue
            except OSError:
                break
            try:
                player_id, x, y = decode_position(packet)
            except ProtocolError as exc:
                LOGGER.warning("Dropped malformed UDP packet from %s: %s", address, exc)
                continue
            LOGGER.debug("Player %d at (%.2f, %.2f) from %s", player_id, x, y, address)

    def serve_forever(self) -> None:
        self.start()
        try:
            while not self._stop.wait(0.25):
                pass
        except KeyboardInterrupt:
            LOGGER.info("Shutdown requested")
        finally:
            self.stop()

    def stop(self) -> None:
        self._stop.set()
        for sock in self._sockets:
            try:
                sock.close()
            except OSError:
                pass
        with self._clients_lock:
            clients = list(self._clients)
        for conn in clients:
            try:
                conn.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
            conn.close()
        for thread in self._threads:
            thread.join(timeout=1.5)


def main() -> None:
    parser = argparse.ArgumentParser(description="Networked 2D game development server")
    parser.add_argument("--host", default=DEFAULT_HOST)
    parser.add_argument("--tcp-port", type=int, default=DEFAULT_TCP_PORT)
    parser.add_argument("--udp-port", type=int, default=DEFAULT_UDP_PORT)
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args()
    logging.basicConfig(
        level=logging.DEBUG if args.verbose else logging.INFO,
        format="%(asctime)s %(levelname)s %(name)s: %(message)s"
    )
    GameServer(ServerConfig(args.host, args.tcp_port, args.udp_port)).serve_forever()


if __name__ == "__main__":
    main()
