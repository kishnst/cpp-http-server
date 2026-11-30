#include "http/HttpParser.hpp"

#include <charconv>
#include <cctype>
#include <limits>
#include <system_error>

namespace http {
namespace {

bool isTokenCharacter(unsigned char character)
{
    if (character <= 32 || character >= 127) {
        return false;
    }
    switch (character) {
    case '(':
    case ')':
    case '<':
    case '>':
    case '@':
    case ',':
    case ';':
    case ':':
    case '\\':
    case '"':
    case '/':
    case '[':
    case ']':
    case '?':
    case '=':
    case '{':
    case '}':
        return false;
    default:
        return true;
    }
}

bool hasInvalidTargetCharacter(std::string_view target)
{
    for (unsigned char character : target) {
        if (character < 33 || character >= 127) {
            return true;
        }
    }
    return false;
}

} // namespace

HttpParser::HttpParser(std::size_t requestLineLimit,
                       std::size_t headerLimit,
                       std::size_t bodyLimit)
    : requestLineLimit_(requestLineLimit),
      headerLimit_(headerLimit),
      bodyLimit_(bodyLimit)
{
}

ParseResult HttpParser::feed(std::string_view data)
{
    if (state_ == State::Complete) {
        return ParseResult::Complete;
    }
    if (state_ == State::Error) {
        return ParseResult::Error;
    }

    buffer_.append(data);

    while (state_ != State::Complete && state_ != State::Error) {
        ParseResult result = ParseResult::Incomplete;
        if (state_ == State::RequestLine) {
            result = parseRequestLine();
        } else if (state_ == State::Headers) {
            result = parseHeaders();
        } else if (state_ == State::Body) {
            result = parseBody();
        }

        if (result == ParseResult::Incomplete) {
            return result;
        }
        if (result == ParseResult::Error) {
            return result;
        }
    }

    return ParseResult::Complete;
}

ParseResult HttpParser::result() const noexcept
{
    if (state_ == State::Complete) {
        return ParseResult::Complete;
    }
    if (state_ == State::Error) {
        return ParseResult::Error;
    }
    return ParseResult::Incomplete;
}

StatusCode HttpParser::errorStatus() const noexcept
{
    return errorStatus_;
}

const HttpRequest& HttpParser::request() const noexcept
{
    return request_;
}

ParseResult HttpParser::parseRequestLine()
{
    const std::size_t lineEnd = buffer_.find("\r\n");
    if (lineEnd == std::string::npos) {
        if (buffer_.size() > requestLineLimit_) {
            fail(StatusCode::UriTooLong);
            return ParseResult::Error;
        }
        return ParseResult::Incomplete;
    }
    if (lineEnd > requestLineLimit_) {
        fail(StatusCode::UriTooLong);
        return ParseResult::Error;
    }

    const std::string_view line(buffer_.data(), lineEnd);
    const std::size_t firstSpace = line.find(' ');
    const std::size_t secondSpace =
        firstSpace == std::string::npos ? std::string::npos : line.find(' ', firstSpace + 1);

    if (firstSpace == std::string::npos ||
        secondSpace == std::string::npos ||
        line.find(' ', secondSpace + 1) != std::string_view::npos) {
        fail(StatusCode::BadRequest);
        return ParseResult::Error;
    }

    const std::string_view methodText = line.substr(0, firstSpace);
    const std::string_view target = line.substr(
        firstSpace + 1, secondSpace - firstSpace - 1);
    const std::string_view version = line.substr(secondSpace + 1);

    request_.method = parseMethod(methodText);
    request_.target.assign(target);
    request_.version.assign(version);

    if (request_.method == Method::Unknown) {
        fail(StatusCode::MethodNotAllowed);
        return ParseResult::Error;
    }
    if (target.empty() || hasInvalidTargetCharacter(target) || target.size() > 2048) {
        fail(target.size() > 2048 ? StatusCode::UriTooLong : StatusCode::BadRequest);
        return ParseResult::Error;
    }
    if (version != "HTTP/1.1") {
        fail(StatusCode::HttpVersionNotSupported);
        return ParseResult::Error;
    }

    buffer_.erase(0, lineEnd + 2);
    state_ = State::Headers;
    return parseHeaders();
}

ParseResult HttpParser::parseHeaders()
{
    std::size_t headerEnd = buffer_.find("\r\n\r\n");
    if (buffer_.compare(0, 2, "\r\n") == 0) {
        headerEnd = 0;
    }
    if (headerEnd == std::string::npos) {
        if (buffer_.size() > headerLimit_) {
            fail(StatusCode::HeaderFieldsTooLarge);
            return ParseResult::Error;
        }
        return ParseResult::Incomplete;
    }
    if (headerEnd > headerLimit_) {
        fail(StatusCode::HeaderFieldsTooLarge);
        return ParseResult::Error;
    }

    const std::string_view headerBlock(buffer_.data(), headerEnd);
    std::size_t lineStart = 0;

    while (lineStart < headerBlock.size()) {
        std::size_t lineEnd = headerBlock.find("\r\n", lineStart);
        if (lineEnd == std::string_view::npos) {
            lineEnd = headerBlock.size();
        }
        const std::string_view line = headerBlock.substr(
            lineStart, lineEnd - lineStart);

        if (line.empty()) {
            fail(StatusCode::BadRequest);
            return ParseResult::Error;
        }
        const std::size_t colon = line.find(':');
        if (colon == std::string_view::npos || colon == 0) {
            fail(StatusCode::BadRequest);
            return ParseResult::Error;
        }

        const std::string_view name = line.substr(0, colon);
        for (unsigned char character : name) {
            if (!isTokenCharacter(character)) {
                fail(StatusCode::BadRequest);
                return ParseResult::Error;
            }
        }

        std::string_view value = line.substr(colon + 1);
        while (!value.empty() &&
               (value.front() == ' ' || value.front() == '\t')) {
            value.remove_prefix(1);
        }
        while (!value.empty() &&
               (value.back() == ' ' || value.back() == '\t')) {
            value.remove_suffix(1);
        }
        for (unsigned char character : value) {
            if (character == '\r' || character == '\n' ||
                (character < 32 && character != '\t')) {
                fail(StatusCode::BadRequest);
                return ParseResult::Error;
            }
        }

        const std::string headerName(name);
        const std::string lowerName =
            [] (std::string_view input) {
                std::string lower(input);
                for (char& character : lower) {
                    character = static_cast<char>(
                        std::tolower(static_cast<unsigned char>(character)));
                }
                return lower;
            }(headerName);

        if (lowerName == "transfer-encoding") {
            fail(StatusCode::BadRequest);
            return ParseResult::Error;
        }
        if (lowerName == "connection") {
            // Parsed in a later phase; valid as an ordinary header for now.
        }
        if (lowerName == "content-length") {
            if (request_.headers.find("Content-Length") != request_.headers.end()) {
                fail(StatusCode::BadRequest);
                return ParseResult::Error;
            }
        }

        request_.headers[headerName] = std::string(value);

        if (lineEnd >= headerBlock.size()) {
            break;
        }
        lineStart = lineEnd + 2;
    }

    buffer_.erase(0, headerEnd + 4);

    const auto contentLengthHeader = request_.headers.find("Content-Length");
    if (contentLengthHeader != request_.headers.end()) {
        const std::string& contentLength = contentLengthHeader->second;
        if (contentLength.empty()) {
            fail(StatusCode::BadRequest);
            return ParseResult::Error;
        }
        if (contentLength.find_first_not_of("0123456789") != std::string::npos) {
            fail(StatusCode::BadRequest);
            return ParseResult::Error;
        }

        std::size_t parsedLength = 0;
        const auto conversion = std::from_chars(
            contentLength.data(),
            contentLength.data() + contentLength.size(),
            parsedLength);
        if (conversion.ec != std::errc{} ||
            conversion.ptr != contentLength.data() + contentLength.size() ||
            parsedLength > bodyLimit_) {
            fail(parsedLength > bodyLimit_
                     ? StatusCode::PayloadTooLarge
                     : StatusCode::BadRequest);
            return ParseResult::Error;
        }
        request_.body.reserve(parsedLength);

        state_ = State::Body;
        return parseBody();
    }

    if (request_.method == Method::Post) {
        fail(StatusCode::LengthRequired);
        return ParseResult::Error;
    }

    state_ = State::Complete;
    return ParseResult::Complete;
}

ParseResult HttpParser::parseBody()
{
    const auto contentLengthHeader = request_.headers.find("Content-Length");
    if (contentLengthHeader == request_.headers.end()) {
        fail(StatusCode::LengthRequired);
        return ParseResult::Error;
    }
    const std::string& contentLength = contentLengthHeader->second;
    if (contentLength.empty()) {
        fail(StatusCode::BadRequest);
        return ParseResult::Error;
    }

    std::size_t parsedLength = 0;
    const auto conversion = std::from_chars(
        contentLength.data(),
        contentLength.data() + contentLength.size(),
        parsedLength);
    if (conversion.ec != std::errc{} ||
        parsedLength > bodyLimit_) {
        fail(parsedLength > bodyLimit_
                 ? StatusCode::PayloadTooLarge
                 : StatusCode::BadRequest);
        return ParseResult::Error;
    }

    if (buffer_.size() < parsedLength) {
        return ParseResult::Incomplete;
    }

    request_.body.assign(buffer_.begin(), buffer_.begin() + parsedLength);
    buffer_.erase(0, parsedLength);
    state_ = State::Complete;
    return ParseResult::Complete;
}

void HttpParser::fail(StatusCode status) noexcept
{
    errorStatus_ = status;
    state_ = State::Error;
}

} // namespace http
