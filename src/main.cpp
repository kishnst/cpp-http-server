#include "net/TcpListener.hpp"
#include "net/TcpSocket.hpp"
#include "http/HttpParser.hpp"
#include "http/HttpResponse.hpp"

#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <unistd.h>

#ifdef SO_NOSIGPIPE
#include <sys/socket.h>
#endif
#include <sys/socket.h>

namespace {

volatile std::sig_atomic_t stopRequested = 0;

void handleStopSignal(int)
{
    stopRequested = 1;
}

bool parsePort(const char* text, std::uint16_t& port)
{
    char* end = nullptr;
    errno = 0;
    const long parsed = std::strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' ||
        parsed < 1 || parsed > 65535) {
        return false;
    }
    port = static_cast<std::uint16_t>(parsed);
    return true;
}

bool sendAll(net::TcpSocket& client, const std::string& data)
{
    std::size_t sentTotal = 0;
    while (sentTotal < data.size()) {
        int sendFlags = 0;
#ifdef MSG_NOSIGNAL
        sendFlags |= MSG_NOSIGNAL;
#endif
        const ssize_t sent = ::send(
            client.get(),
            data.data() + sentTotal,
            data.size() - sentTotal,
            sendFlags);

        if (sent > 0) {
            sentTotal += static_cast<std::size_t>(sent);
            continue;
        }
        if (sent == 0) {
            return false;
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EPIPE) {
            return false;
        }
        std::cerr << "send() failed: " << std::strerror(errno) << '\n';
        return false;
    }
    return true;
}

bool handleHttpConnection(net::TcpSocket& client)
{
    http::HttpParser parser;
    char buffer[4096];

    while (parser.result() == http::ParseResult::Incomplete) {
        const ssize_t received = ::recv(client.get(), buffer, sizeof(buffer), 0);
        if (received > 0) {
            const http::ParseResult result = parser.feed(
                std::string_view(buffer, static_cast<std::size_t>(received)));
            if (result == http::ParseResult::Error) {
                const http::HttpResponse response = http::makeTextResponse(
                    parser.errorStatus(),
                    "Bad HTTP request\n");
                return sendAll(client, http::serializeResponse(response, true));
            }
            continue;
        }
        if (received == 0) {
            return false;
        }
        if (errno == EINTR) {
            continue;
        }
        std::cerr << "recv() failed: " << std::strerror(errno) << '\n';
        return false;
    }

    if (parser.result() != http::ParseResult::Complete) {
        return false;
    }

    http::HttpResponse response;
    const http::HttpRequest& request = parser.request();
    if (request.method == http::Method::Post) {
        response = http::makeTextResponse(
            http::StatusCode::Ok,
            std::string(request.body.begin(), request.body.end()));
    } else if (request.target == "/missing") {
        response = http::makeTextResponse(
            http::StatusCode::NotFound, "Not Found\n");
    } else {
        response = http::makeTextResponse(
            http::StatusCode::Ok, "Hello from custom HTTP server\n");
    }

    const bool includeBody =
        request.method != http::Method::Head;
    return sendAll(client, http::serializeResponse(response, includeBody));
}

} // namespace

int main(int argc, char* argv[])
{
    std::uint16_t port = 8080;
    if (argc > 2) {
        std::cerr << "Usage: " << argv[0] << " [port]\n";
        return 2;
    }
    if (argc == 2 && !parsePort(argv[1], port)) {
        std::cerr << "Invalid port: " << argv[1] << '\n';
        return 2;
    }

    std::signal(SIGINT, handleStopSignal);
    std::signal(SIGTERM, handleStopSignal);
#ifndef MSG_NOSIGNAL
    std::signal(SIGPIPE, SIG_IGN);
#endif

    try {
        net::TcpListener listener("127.0.0.1", port);
        std::cout << "Listening on 127.0.0.1:" << port << '\n';
        std::cout << "Press Ctrl+C to stop.\n";

        while (!stopRequested) {
            std::optional<net::TcpSocket> client = listener.accept(250);
            if (!client) {
                continue;
            }

            std::cout << "Accepted connection\n";
            try {
                handleHttpConnection(*client);
            } catch (const std::exception& error) {
                std::cerr << "Connection handling failed: "
                          << error.what() << '\n';
                const http::HttpResponse response =
                    http::makeTextResponse(
                        http::StatusCode::InternalServerError,
                        "Internal Server Error\n");
                sendAll(*client, http::serializeResponse(response, true));
            }
            std::cout << "Closed connection\n";
        }

        std::cout << "\nShutdown requested\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Fatal error: " << error.what() << '\n';
        return 1;
    }
}
