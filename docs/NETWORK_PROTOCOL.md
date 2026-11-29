# Network protocol

## TCP framing

Every TCP message is framed as:

| Field | Size | Encoding |
|---|---:|---|
| Payload length | 4 bytes | unsigned little-endian integer |
| Payload | N bytes | message-specific |

The server rejects zero-length payloads and payloads larger than 64 KiB. TCP is a byte stream, so readers must accumulate bytes until the declared frame length is available.

### Login request

The current C++ client sends the legacy binary payload:

| Field | Size |
|---|---:|
| Username length | 4 bytes, little-endian |
| Username | declared length, UTF-8 |
| Password length | 4 bytes, little-endian |
| Password | declared length, UTF-8 |

The server additionally accepts this JSON form:

```json
{"type":"login","username":"player","password":"development-only"}
```

### Login response

The Python server returns a framed JSON message:

```json
{"type":"login_result","accepted":true}
```

The current C++ client does not yet consume this response; implementing a client-side login state machine is a follow-up task.

## UDP position packet

UDP datagrams contain exactly 12 bytes:

| Field | Size | Encoding |
|---|---:|---|
| Player ID | 4 bytes | unsigned little-endian integer |
| X | 4 bytes | IEEE-754 float32 little-endian |
| Y | 4 bytes | IEEE-754 float32 little-endian |

The server drops packets with incorrect lengths or non-finite coordinates. UDP delivery is best-effort and packets may be lost, duplicated or reordered. A production protocol should add sequence numbers, session identity, authentication and server-side movement validation.
