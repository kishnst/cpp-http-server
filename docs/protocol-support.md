# Protocol Support

## Implemented in Phase 2

- HTTP/1.1 request lines
- GET, HEAD, and POST methods
- Case-insensitive header field names
- Header validation
- `Content-Length` request-body framing
- CRLF-formatted status lines and headers
- Automatic response `Content-Length`
- HEAD responses without a message body

## Status codes

| Code | Meaning |
|---|---|
| 200 | Request handled successfully |
| 400 | Malformed request or unsupported framing |
| 404 | Unknown Phase 2 target |
| 405 | Unsupported method |
| 411 | POST missing `Content-Length` |
| 413 | Body exceeds the configured limit |
| 414 | Request target exceeds its configured limit |
| 431 | Headers exceed the configured limit |
| 500 | Server-side handling exception |
| 505 | HTTP version is not HTTP/1.1 |

## Limits

- Request line: 8 KiB
- Header block: 16 KiB
- Request body: 1 MiB

## Intentionally unsupported

- Transfer-Encoding: chunked
- Expect: 100-continue
- HTTP pipelining
- Persistent connections
- Routing and static files
- HTTP request trailers

Unsupported transfer framing is rejected rather than guessed. Pipelining is
not implemented, and a connection closes after one parsed request in Phase 2.
