# Pub-Sub TCP/UDP Broker (C++)

A minimal publish-subscribe system for a networking class assignment. The server ingests UDP datagrams and forwards them to TCP clients based on topic subscriptions. Multiplexed I/O is handled with `poll()`, and a small application-level protocol (STP) wraps every message for consistent parsing.

This repository includes:
- A TCP server that manages client connections and subscriptions.
- A TCP subscriber client that can subscribe/unsubscribe and receive messages.
- Utility helpers for socket handling, protocol framing, and payload parsing.

## Features

- **UDP to TCP fan-out** based on topic matching
- **Topic wildcards** with `+` (single level) and `*` (multi-level)
- **Application protocol (STP)** with `request` and `subscription` frames
- **Binary payload parsing** for INT, SHORT_REAL, FLOAT, and STRING
- **Defensive networking** (error checking, `TCP_NODELAY`, and graceful disconnects)

## Build

```bash
make
```

Outputs:
- `server`
- `subscriber`

Clean:

```bash
make clean
```

## Run

Start the server with a listening port:

```bash
./server 12345
```

Start a TCP subscriber:

```bash
./subscriber <client_id> <server_ip> <server_port>
```

Example:

```bash
./subscriber alice 127.0.0.1 12345
```

## Subscriber Commands

```text
subscribe <topic>
unsubscribe <topic>
exit
```

Examples:

```text
subscribe weather/+/temperature
subscribe sports/*
unsubscribe weather/+/temperature
exit
```

## Topic Matching Rules

- `+` matches exactly one path segment
- `*` matches any remaining segments

Examples:

- `sports/+` matches `sports/football` but not `sports/football/europe`
- `sports/*` matches both `sports/football` and `sports/football/europe`

## Protocol Overview

The application-level protocol used between server and subscribers is **STP (Simple Transfer Protocol)**:

- `flag = STP_REQUEST` for control commands (connect, subscribe, unsubscribe, disconnect)
- `flag = STP_SUBS` for forwarded UDP publications

On the wire, the server receives raw UDP packets in TTP format, then wraps them in an STP subscription frame before forwarding to TCP clients.

## Project Layout

- **server.cpp**: TCP/UDP broker, subscription management, and fan-out logic
- **subscriber.cpp**: CLI client with `poll()` for stdin + socket
- **utils.cpp / utils.hpp**: socket helpers, protocol helpers, payload parsing, topic matching
- **protocols.hpp**: TTP/STP structs and constants

## Notes

- The TCP client ID must be unique; duplicate connections are rejected.
- `TCP_NODELAY` is enabled to avoid Nagle delays.
- The server supports concurrent TCP clients and UDP publishers via `poll()`.

## Example Session

Terminal 1:

```bash
./server 12345
```

Terminal 2:

```bash
./subscriber bob 127.0.0.1 12345
subscribe sensors/+/temp
```

When a UDP publisher sends a matching topic, the subscriber prints:

```text
<ip>:<port> - sensors/room1/temp - FLOAT - 23.5
```

## License

This project is for educational purposes. If you plan to reuse it, please check your university policy first.