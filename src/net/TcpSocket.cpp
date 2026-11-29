#include "net/TcpSocket.hpp"

#include <unistd.h>

namespace net {

TcpSocket::TcpSocket(int fileDescriptor) noexcept
    : fileDescriptor_(fileDescriptor)
{
}

TcpSocket::~TcpSocket()
{
    close();
}

TcpSocket::TcpSocket(TcpSocket&& other) noexcept
    : fileDescriptor_(other.release())
{
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept
{
    if (this != &other) {
        reset(other.release());
    }
    return *this;
}

int TcpSocket::get() const noexcept
{
    return fileDescriptor_;
}

bool TcpSocket::isOpen() const noexcept
{
    return fileDescriptor_ >= 0;
}

void TcpSocket::close() noexcept
{
    reset();
}

int TcpSocket::release() noexcept
{
    return std::exchange(fileDescriptor_, -1);
}

void TcpSocket::reset(int fileDescriptor) noexcept
{
    if (isOpen()) {
        ::close(fileDescriptor_);
    }
    fileDescriptor_ = fileDescriptor;
}

void TcpSocket::swap(TcpSocket& other) noexcept
{
    std::swap(fileDescriptor_, other.fileDescriptor_);
}

} // namespace net
