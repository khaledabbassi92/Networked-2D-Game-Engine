import math
import socket
import struct
import threading
import unittest

from server.server import (
    GameServer, ProtocolError, ServerConfig, decode_login, decode_position,
    encode_frame, receive_frame, receive_exact
)


class ProtocolTests(unittest.TestCase):
    def test_decode_legacy_cpp_login_packet(self):
        username, password = b"player", b"secret"
        payload = struct.pack("<I", len(username)) + username
        payload += struct.pack("<I", len(password)) + password
        self.assertEqual(decode_login(payload), ("player", "secret"))

    def test_decode_json_login(self):
        self.assertEqual(
            decode_login(b'{"type":"login","username":"player","password":"secret"}'),
            ("player", "secret"),
        )

    def test_reject_invalid_login(self):
        with self.assertRaises(ProtocolError):
            decode_login(b'{"type":"login","username":"","password":"secret"}')

    def test_decode_position(self):
        self.assertEqual(decode_position(struct.pack("<Iff", 7, 1.5, -2.0)),
                         (7, 1.5, -2.0))

    def test_reject_wrong_position_size(self):
        with self.assertRaises(ProtocolError):
            decode_position(b"short")

    def test_reject_non_finite_position(self):
        with self.assertRaises(ProtocolError):
            decode_position(struct.pack("<Iff", 1, math.nan, 0.0))

    def test_frame_round_trip_and_partial_reads(self):
        left, right = socket.socketpair()
        try:
            frame = encode_frame(b"hello")
            writer = threading.Thread(target=lambda: [left.send(frame[i:i+1]) for i in range(len(frame))])
            writer.start()
            self.assertEqual(receive_frame(right), b"hello")
            writer.join()
        finally:
            left.close()
            right.close()

    def test_receive_exact_eof(self):
        left, right = socket.socketpair()
        left.close()
        try:
            self.assertIsNone(receive_exact(right, 4))
        finally:
            right.close()

    def test_reject_truncated_tcp_frame(self):
        left, right = socket.socketpair()
        try:
            left.sendall(struct.pack("<I", 5) + b"ab")
            left.close()
            with self.assertRaises(ProtocolError):
                receive_frame(right)
        finally:
            right.close()

    def test_reject_oversized_tcp_frame(self):
        left, right = socket.socketpair()
        try:
            left.sendall(struct.pack("<I", 64 * 1024 + 1))
            with self.assertRaises(ProtocolError):
                receive_frame(right)
        finally:
            left.close()
            right.close()


class ServerIntegrationTests(unittest.TestCase):
    def test_server_accepts_multiple_tcp_clients(self):
        # Reserve ephemeral ports, then release them before server binds.
        probe_tcp = socket.socket()
        probe_udp = socket.socket()
        probe_tcp.bind(("127.0.0.1", 0))
        probe_udp.bind(("127.0.0.1", 0))
        tcp_port, udp_port = probe_tcp.getsockname()[1], probe_udp.getsockname()[1]
        probe_tcp.close()
        probe_udp.close()

        server = GameServer(ServerConfig("127.0.0.1", tcp_port, udp_port))
        server.start()
        try:
            for _ in range(2):
                with socket.create_connection(("127.0.0.1", tcp_port), timeout=2) as client:
                    payload = b'{"type":"login","username":"tester","password":"pass"}'
                    client.sendall(encode_frame(payload))
                    response = receive_frame(client)
                    self.assertIn(b'"accepted":true', response)
        finally:
            server.stop()


if __name__ == "__main__":
    unittest.main()
