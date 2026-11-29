#include "net/TcpListener.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <stdexcept>

namespace net {
namespace {

[[noreturn]] void throwSystemError(const char* operation)
{
    throw std::runtime_error(
        std::string(operation) + ": " + std::strerror(errno));
}

} // namespace

TcpListener::TcpListener(std::string address, std::uint16_t port)
{
    const int descriptor = ::socket(AF_INET, SOCK_STREAM, 0);
    if (descriptor < 0) {
        throwSystemError("socket()");
    }
    listeningSocket_.reset(descriptor);

    int reuseAddress = 1;
    if (::setsockopt(
            listeningSocket_.get(),
            SOL_SOCKET,
            SO_REUSEADDR,
            &reuseAddress,
            sizeof(reuseAddress)) < 0) {
        throwSystemError("setsockopt(SO_REUSEADDR)");
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);
    if (::inet_pton(AF_INET, address.c_str(), &serverAddress.sin_addr) != 1) {
        throw std::invalid_argument("Invalid IPv4 listen address: " + address);
    }

    if (::bind(
            listeningSocket_.get(),
            reinterpret_cast<const sockaddr*>(&serverAddress),
            sizeof(serverAddress)) < 0) {
        throwSystemError("bind()");
    }

    if (::listen(listeningSocket_.get(), SOMAXCONN) < 0) {
        throwSystemError("listen()");
    }
}

std::optional<TcpSocket> TcpListener::accept(int timeoutMilliseconds)
{
    pollfd descriptor{};
    descriptor.fd = listeningSocket_.get();
    descriptor.events = POLLIN;

    const int pollResult = ::poll(&descriptor, 1, timeoutMilliseconds);
    if (pollResult < 0) {
        if (errno == EINTR) {
            return std::nullopt;
        }
        throwSystemError("poll()");
    }
    if (pollResult == 0) {
        return std::nullopt;
    }
    if ((descriptor.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0) {
        throw std::runtime_error("Listening socket became invalid");
    }
    if ((descriptor.revents & POLLIN) == 0) {
        return std::nullopt;
    }

    sockaddr_in clientAddress{};
    socklen_t clientAddressLength = sizeof(clientAddress);

    for (;;) {
        const int descriptor = ::accept(
            listeningSocket_.get(),
            reinterpret_cast<sockaddr*>(&clientAddress),
            &clientAddressLength);
        if (descriptor >= 0) {
#ifdef SO_NOSIGPIPE
            int noSigPipe = 1;
            ::setsockopt(
                descriptor,
                SOL_SOCKET,
                SO_NOSIGPIPE,
                &noSigPipe,
                sizeof(noSigPipe));
#endif
            return TcpSocket(descriptor);
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return std::nullopt;
        }
        throwSystemError("accept()");
    }
}

} // namespace net
