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

        for message in (b"hello", b"second connection"):
            with socket.create_connection(("127.0.0.1", port), timeout=2) as client:
                client.sendall(message)
                response = bytearray()
                while len(response) < len(message):
                    chunk = client.recv(4096)
                    if not chunk:
                        break
                    response.extend(chunk)
                assert bytes(response) == message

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
