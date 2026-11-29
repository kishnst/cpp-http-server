# Custom HTTP Server

A C++17 project for building an HTTP/1.1 server from POSIX TCP sockets.

## Phase 1 status

The current executable is a sequential TCP echo server. It demonstrates:

- POSIX socket creation
- Address reuse configuration
- Binding and listening
- Sequential connection acceptance
- RAII socket descriptor ownership
- Partial send handling
- `SIGINT` and `SIGTERM` shutdown

HTTP parsing, routing, and concurrency are not implemented yet.

## Requirements

- A POSIX development environment
- C++17 compiler
- CMake 3.16 or newer
- Python 3 for the integration test

## Build and run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/custom_http_server 8080
```

Use `127.0.0.1:8080` as the listen address.

## Test manually

With the server running, use a TCP client:

```bash
nc 127.0.0.1 8080
```

Text sent through `nc` should be echoed back. Press `Ctrl+C` in the server
terminal to request graceful shutdown.

## Automated test

```bash
ctest --test-dir build --output-on-failure
```
