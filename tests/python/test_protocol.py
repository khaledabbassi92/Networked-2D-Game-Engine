import math
import struct
import unittest

from server.protocol import ProtocolError, decode_login, decode_position


class ProtocolTests(unittest.TestCase):
    def test_decode_login_matches_client_wire_format(self):
        username, password = b"player", b"secret"
        payload = struct.pack("<I", len(username)) + username + struct.pack("<I", len(password)) + password
        self.assertEqual(decode_login(payload), ("player", "secret"))

    def test_rejects_empty_username(self):
        payload = struct.pack("<I", 0) + struct.pack("<I", 0)
        with self.assertRaises(ProtocolError):
            decode_login(payload)

    def test_rejects_truncated_and_trailing_login_data(self):
        with self.assertRaises(ProtocolError):
            decode_login(b"\x05\x00")
        payload = struct.pack("<I", 1) + b"a" + struct.pack("<I", 0) + b"x"
        with self.assertRaises(ProtocolError):
            decode_login(payload)

    def test_decode_position(self):
        packet = struct.pack("<Iff", 7, 12.5, -3.25)
        self.assertEqual(decode_position(packet), (7, 12.5, -3.25))

    def test_rejects_bad_position(self):
        with self.assertRaises(ProtocolError):
            decode_position(b"short")
        with self.assertRaises(ProtocolError):
            decode_position(struct.pack("<Iff", 1, math.inf, 0.0))


if __name__ == "__main__":
    unittest.main()
