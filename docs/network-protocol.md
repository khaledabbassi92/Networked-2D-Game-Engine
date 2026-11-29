# Current development wire protocol

All integer and float fields are little-endian. TCP messages are framed by a 32-bit unsigned payload length. The server rejects empty frames and frames larger than 64 KiB.

## TCP login payload

| Field | Type | Meaning |
|---|---|---|
| username length | `uint32` | UTF-8 byte length, maximum 32 |
| username | bytes | Non-empty UTF-8 username |
| password length | `uint32` | UTF-8 byte length, maximum 128 |
| password | bytes | UTF-8 password bytes |

The client currently sends this payload from `NetworkManager::sendLoginRequest`. The server validates its structure but deliberately does not authenticate, store or log the password. No login response is implemented yet.

## UDP position payload

| Field | Type | Meaning |
|---|---|---|
| player ID | `uint32` | Player identifier |
| x | `float32` | World X coordinate |
| y | `float32` | World Y coordinate |

The packet is exactly 12 bytes. Non-finite coordinates and malformed packet lengths are discarded. UDP delivery is best-effort and has no sequencing, acknowledgement, authentication or anti-replay protection.

## Compatibility warning

This protocol is an initial development format, not a stable public API. Any future incompatible change should introduce a protocol version and update both client and server together.
