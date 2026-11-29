"""Binary protocol helpers shared by the TCP and UDP server paths."""
from __future__ import annotations

import math
import struct

MAX_FRAME_SIZE = 64 * 1024
MAX_USERNAME_BYTES = 32
MAX_PASSWORD_BYTES = 128
LOGIN_LENGTH = struct.Struct("<I")
POSITION_PACKET = struct.Struct("<Iff")


class ProtocolError(ValueError):
    """Raised when a client sends a malformed or unsupported packet."""


def decode_login(payload: bytes) -> tuple[str, str]:
    """Decode username/password payload sent by NetworkManager::sendLoginRequest."""
    offset = 0
    fields: list[str] = []
    for field_name, maximum in (("username", MAX_USERNAME_BYTES), ("password", MAX_PASSWORD_BYTES)):
        if len(payload) - offset < LOGIN_LENGTH.size:
            raise ProtocolError(f"missing {field_name} length")
        (length,) = LOGIN_LENGTH.unpack_from(payload, offset)
        offset += LOGIN_LENGTH.size
        if length > maximum:
            raise ProtocolError(f"{field_name} exceeds {maximum} bytes")
        if len(payload) - offset < length:
            raise ProtocolError(f"truncated {field_name}")
        raw = payload[offset:offset + length]
        offset += length
        try:
            fields.append(raw.decode("utf-8", errors="strict"))
        except UnicodeDecodeError as exc:
            raise ProtocolError(f"{field_name} is not valid UTF-8") from exc
    if offset != len(payload):
        raise ProtocolError("unexpected trailing bytes in login packet")
    username, password = fields
    if not username.strip():
        raise ProtocolError("username cannot be empty")
    return username, password


def decode_position(payload: bytes) -> tuple[int, float, float]:
    if len(payload) != POSITION_PACKET.size:
        raise ProtocolError(f"position packet must be exactly {POSITION_PACKET.size} bytes")
    player_id, x, y = POSITION_PACKET.unpack(payload)
    if not math.isfinite(x) or not math.isfinite(y):
        raise ProtocolError("position coordinates must be finite")
    return player_id, x, y
