import signal
import socket
import subprocess
import sys
import time


def reserve_port():
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as probe:
        probe.bind(("127.0.0.1", 0))
        return probe.getsockname()[1]


def wait_for_server(port, process, attempts=50):
    for _ in range(attempts):
        if process.poll() is not None:
            raise RuntimeError(
                "Server exited before becoming ready with code "
                f"{process.returncode}"
            )
        try:
            with socket.create_connection(("127.0.0.1", port), timeout=0.1):
                return
        except OSError:
            time.sleep(0.05)
    raise RuntimeError("Server did not become ready")


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: test_tcp_server.py <server executable>")

    port = reserve_port()
    server = subprocess.Popen(
        [sys.argv[1], str(port)],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )

    try:
        wait_for_server(port, server)

        def request(payload):
            with socket.create_connection(("127.0.0.1", port), timeout=2) as client:
                client.sendall(payload)
                client.shutdown(socket.SHUT_WR)
                response = bytearray()
                while True:
                    chunk = client.recv(4096)
                    if not chunk:
                        break
                    response.extend(chunk)
                return bytes(response)

        get_response = request(
            b"GET / HTTP/1.1\r\nHost: localhost\r\n\r\n"
        )
        assert get_response.startswith(b"HTTP/1.1 200 OK\r\n")
        assert b"Content-Length:" in get_response
        assert get_response.endswith(b"\r\n\r\nHello from custom HTTP server\n")

        head_response = request(
            b"HEAD /hello HTTP/1.1\r\nHost: localhost\r\n\r\n"
        )
        assert head_response.startswith(b"HTTP/1.1 200 OK\r\n")
        assert b"\r\n\r\n" in head_response
        assert b"Hello from custom HTTP server" not in head_response

        post_response = request(
            b"POST /echo HTTP/1.1\r\n"
            b"Content-Length: 5\r\n"
            b"\r\n"
            b"hello"
        )
        assert post_response.startswith(b"HTTP/1.1 200 OK\r\n")
        assert post_response.endswith(b"\r\n\r\nhello")

        bad_response = request(b"GET\r\n\r\n")
        assert bad_response.startswith(b"HTTP/1.1 400 Bad Request\r\n")

        missing_length = request(
            b"POST /echo HTTP/1.1\r\nHost: localhost\r\n\r\n"
        )
        assert missing_length.startswith(b"HTTP/1.1 411 Length Required\r\n")

        unsupported = request(
            b"GET / HTTP/1.0\r\nHost: localhost\r\n\r\n"
        )
        assert unsupported.startswith(
            b"HTTP/1.1 505 HTTP Version Not Supported\r\n"
        )

        not_found = request(
            b"GET /missing HTTP/1.1\r\nHost: localhost\r\n\r\n"
        )
        assert not_found.startswith(b"HTTP/1.1 404 Not Found\r\n")

        server.send_signal(signal.SIGINT)
        return_code = server.wait(timeout=3)
        assert return_code == 0, f"Server returned {return_code}"

        stdout, stderr = server.communicate(timeout=1)
        assert "Shutdown requested" in stdout
        assert stderr == ""
    finally:
        if server.poll() is None:
            server.kill()
            server.wait(timeout=3)


if __name__ == "__main__":
    main()
