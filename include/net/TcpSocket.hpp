#pragma once

#include <utility>

namespace net {

class TcpSocket {
public:
    TcpSocket() noexcept = default;
    explicit TcpSocket(int fileDescriptor) noexcept;
    ~TcpSocket();

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    TcpSocket(TcpSocket&& other) noexcept;
    TcpSocket& operator=(TcpSocket&& other) noexcept;

    [[nodiscard]] int get() const noexcept;
    [[nodiscard]] bool isOpen() const noexcept;

    void close() noexcept;
    [[nodiscard]] int release() noexcept;
    void reset(int fileDescriptor = -1) noexcept;
    void swap(TcpSocket& other) noexcept;

private:
    int fileDescriptor_ = -1;
};

} // namespace net
