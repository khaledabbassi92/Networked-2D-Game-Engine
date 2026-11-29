import socket
import struct
import time
import unittest

from server.server import GameServer, receive_exact


def unused_port(sock_type):
    with socket.socket(socket.AF_INET, sock_type) as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


class ServerIntegrationTests(unittest.TestCase):
    def test_receive_exact_handles_fragmented_stream(self):
        left, right = socket.socketpair()
        try:
            right.sendall(b"ab")
            right.sendall(b"cd")
            self.assertEqual(receive_exact(left, 4), b"abcd")
        finally:
            left.close()
            right.close()

    def test_server_accepts_multiple_tcp_clients_and_udp_updates(self):
        tcp_port = unused_port(socket.SOCK_STREAM)
        udp_port = unused_port(socket.SOCK_DGRAM)
        server = GameServer("127.0.0.1", tcp_port, udp_port)
        clients = []
        server.start()
        try:
            username = b"tester"
            password = b"not-logged"
            payload = (struct.pack("<I", len(username)) + username +
                       struct.pack("<I", len(password)) + password)
            frame = struct.pack("<I", len(payload)) + payload
            for _ in range(2):
                client = socket.create_connection(("127.0.0.1", tcp_port), timeout=2)
                clients.append(client)
                client.sendall(frame)

            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as udp:
                udp.sendto(struct.pack("<Iff", 19, 23.5, -4.0), ("127.0.0.1", udp_port))

            deadline = time.monotonic() + 2
            while time.monotonic() < deadline:
                with server._positions_lock:
                    if 19 in server.positions:
                        break
                time.sleep(0.01)
            with server._positions_lock:
                self.assertEqual(server.positions.get(19), (23.5, -4.0))
        finally:
            for client in clients:
                client.close()
            server.close()


if __name__ == "__main__":
    unittest.main()
