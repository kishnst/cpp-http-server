#pragma once

#include "net/TcpSocket.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace net {

class TcpListener {
public:
    TcpListener(std::string address, std::uint16_t port);
    ~TcpListener() = default;

    TcpListener(const TcpListener&) = delete;
    TcpListener& operator=(const TcpListener&) = delete;
    TcpListener(TcpListener&&) noexcept = default;
    TcpListener& operator=(TcpListener&&) noexcept = default;

    [[nodiscard]] std::optional<TcpSocket> accept(int timeoutMilliseconds);

private:
    TcpSocket listeningSocket_;
};

} // namespace net
