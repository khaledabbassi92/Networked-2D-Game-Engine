"""Small threaded TCP/UDP development server for the 2D engine protocol."""
from __future__ import annotations

import argparse
import logging
import signal
import socket
import struct
import threading
from typing import Optional

try:
    from .protocol import MAX_FRAME_SIZE, ProtocolError, decode_login, decode_position
except ImportError:  # Supports `python server/server.py` from the repository root.
    from protocol import MAX_FRAME_SIZE, ProtocolError, decode_login, decode_position

LOG = logging.getLogger("game-server")
FRAME_LENGTH = struct.Struct("<I")


def receive_exact(connection: socket.socket, size: int) -> Optional[bytes]:
    """Read exactly size bytes; return None for a clean/partial disconnect."""
    chunks = bytearray()
    while len(chunks) < size:
        try:
            chunk = connection.recv(size - len(chunks))
        except socket.timeout:
            continue
        if not chunk:
            return None
        chunks.extend(chunk)
    return bytes(chunks)


class GameServer:
    def __init__(self, host: str = "127.0.0.1", tcp_port: int = 4444, udp_port: int = 4445):
        self.host = host
        self.tcp_port = tcp_port
        self.udp_port = udp_port
        self.stop_event = threading.Event()
        self._tcp_socket: Optional[socket.socket] = None
        self._udp_socket: Optional[socket.socket] = None
        self._threads: list[threading.Thread] = []
        self._clients_lock = threading.Lock()
        self._clients: set[threading.Thread] = set()
        self._client_sockets: set[socket.socket] = set()
        self._positions_lock = threading.Lock()
        self.positions: dict[int, tuple[float, float]] = {}

    def start(self) -> None:
        self._tcp_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self._tcp_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self._tcp_socket.bind((self.host, self.tcp_port))
        self._tcp_socket.listen()
        self._tcp_socket.settimeout(0.5)

        self._udp_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self._udp_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self._udp_socket.bind((self.host, self.udp_port))
        self._udp_socket.settimeout(0.5)

        self._threads = [
            threading.Thread(target=self._accept_clients, name="tcp-accept", daemon=True),
            threading.Thread(target=self._receive_positions, name="udp-receiver", daemon=True),
        ]
        for thread in self._threads:
            thread.start()
        LOG.info("TCP listening on %s:%d; UDP listening on %s:%d", self.host, self.tcp_port, self.host, self.udp_port)

    def _accept_clients(self) -> None:
        assert self._tcp_socket is not None
        while not self.stop_event.is_set():
            try:
                connection, address = self._tcp_socket.accept()
            except socket.timeout:
                continue
            except OSError:
                if not self.stop_event.is_set():
                    LOG.exception("TCP accept failed")
                break
            connection.settimeout(1.0)
            worker = threading.Thread(target=self._handle_client, args=(connection, address), daemon=True)
            with self._clients_lock:
                self._clients.add(worker)
                self._client_sockets.add(connection)
            worker.start()

    def _handle_client(self, connection: socket.socket, address: tuple) -> None:
        current = threading.current_thread()
        LOG.info("TCP client connected: %s:%s", *address[:2])
        try:
            while not self.stop_event.is_set():
                raw_length = receive_exact(connection, FRAME_LENGTH.size)
                if raw_length is None:
                    break
                (frame_size,) = FRAME_LENGTH.unpack(raw_length)
                if frame_size == 0 or frame_size > MAX_FRAME_SIZE:
                    LOG.warning("Rejected invalid frame size %d from %s", frame_size, address)
                    break
                payload = receive_exact(connection, frame_size)
                if payload is None:
                    break
                try:
                    username, _password = decode_login(payload)
                except ProtocolError as exc:
                    LOG.warning("Rejected malformed login from %s: %s", address, exc)
                    break
                # Never log or persist credentials. Authentication is intentionally not implemented.
                LOG.info("Login packet received for user '%s' from %s:%s (authentication not configured)", username, *address[:2])
        except (ConnectionError, OSError):
            LOG.debug("TCP client connection ended: %s", address)
        finally:
            connection.close()
            with self._clients_lock:
                self._clients.discard(current)
                self._client_sockets.discard(connection)
            LOG.info("TCP client disconnected: %s", address)

    def _receive_positions(self) -> None:
        assert self._udp_socket is not None
        while not self.stop_event.is_set():
            try:
                packet, address = self._udp_socket.recvfrom(2048)
            except socket.timeout:
                continue
            except OSError:
                if not self.stop_event.is_set():
                    LOG.exception("UDP receive failed")
                break
            try:
                player_id, x, y = decode_position(packet)
            except ProtocolError as exc:
                LOG.debug("Dropped invalid UDP packet from %s: %s", address, exc)
                continue
            with self._positions_lock:
                self.positions[player_id] = (x, y)
            LOG.debug("Position update player=%d x=%.2f y=%.2f", player_id, x, y)

    def close(self) -> None:
        self.stop_event.set()
        for sock in (self._tcp_socket, self._udp_socket):
            if sock is not None:
                try:
                    sock.close()
                except OSError:
                    pass
        for thread in self._threads:
            thread.join(timeout=2.0)
        with self._clients_lock:
            workers = list(self._clients)
            client_sockets = list(self._client_sockets)
        for connection in client_sockets:
            try:
                connection.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
            try:
                connection.close()
            except OSError:
                pass
        for worker in workers:
            worker.join(timeout=1.0)
        LOG.info("Server stopped")


def main() -> int:
    parser = argparse.ArgumentParser(description="Networked 2D game development server")
    parser.add_argument("--host", default="127.0.0.1", help="bind address (use 0.0.0.0 to expose on LAN)")
    parser.add_argument("--tcp-port", type=int, default=4444)
    parser.add_argument("--udp-port", type=int, default=4445)
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args()
    logging.basicConfig(level=logging.DEBUG if args.verbose else logging.INFO,
                        format="%(asctime)s %(levelname)s %(name)s: %(message)s")
    server = GameServer(args.host, args.tcp_port, args.udp_port)
    try:
        server.start()
        stop = threading.Event()
        signal.signal(signal.SIGINT, lambda *_: stop.set())
        if hasattr(signal, "SIGTERM"):
            signal.signal(signal.SIGTERM, lambda *_: stop.set())
        while not stop.wait(0.5):
            pass
    except OSError as exc:
        LOG.error("Could not start server: %s", exc)
        return 1
    finally:
        server.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
