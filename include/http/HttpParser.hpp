#pragma once

#include "http/HttpTypes.hpp"

#include <cstddef>
#include <string>
#include <string_view>

namespace http {

enum class ParseResult {
    Incomplete,
    Complete,
    Error,
};

class HttpParser {
public:
    HttpParser(std::size_t requestLineLimit = 8192,
               std::size_t headerLimit = 16384,
               std::size_t bodyLimit = 1048576);

    ParseResult feed(std::string_view data);
    [[nodiscard]] ParseResult result() const noexcept;
    [[nodiscard]] StatusCode errorStatus() const noexcept;
    [[nodiscard]] const HttpRequest& request() const noexcept;

private:
    enum class State {
        RequestLine,
        Headers,
        Body,
        Complete,
        Error,
    };

    ParseResult parseRequestLine();
    ParseResult parseHeaders();
    ParseResult parseBody();
    void fail(StatusCode status) noexcept;

    std::size_t requestLineLimit_;
    std::size_t headerLimit_;
    std::size_t bodyLimit_;
    State state_ = State::RequestLine;
    StatusCode errorStatus_ = StatusCode::BadRequest;
    std::string buffer_;
    HttpRequest request_;
};

} // namespace http
