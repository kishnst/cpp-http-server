# Custom HTTP Server

A C++17 project for building an HTTP/1.1 server from POSIX TCP sockets.

## Phase 1 and 2 status

The current executable is a sequential HTTP/1.1 server. It demonstrates:

- POSIX socket creation
- Address reuse configuration
- Binding and listening
- Sequential connection acceptance
- RAII socket descriptor ownership
- Incremental HTTP request parsing
- Content-Length body framing
- HTTP response serialization
- Partial receive and send handling
- `SIGINT` and `SIGTERM` shutdown

Routing, static files, concurrency, persistent connections, and chunked transfer
encoding are not implemented yet.

## HTTP support

- Methods: GET, HEAD, POST
- Statuses: 200, 400, 404, 405, 411, 413, 414, 431, 500, 505
- Header names are matched case-insensitively
- POST bodies use `Content-Length`
- HEAD responses omit the body while retaining `Content-Length`

This phase closes one connection after one HTTP request.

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

With the server running, use `curl`:

```bash
curl -i http://127.0.0.1:8080/
curl -i -X POST -d 'hello' http://127.0.0.1:8080/echo
curl -I http://127.0.0.1:8080/hello
```

Press `Ctrl+C` in the server
terminal to request graceful shutdown.

## Automated test

```bash
ctest --test-dir build --output-on-failure
```
