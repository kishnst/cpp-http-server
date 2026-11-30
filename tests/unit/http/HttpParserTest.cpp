#include "http/HttpParser.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

void testCompleteGet()
{
    http::HttpParser parser;
    require(
        parser.feed("GET /hello HTTP/1.1\r\nHost: example.com\r\n\r\n") ==
            http::ParseResult::Complete,
        "valid GET should complete");
    require(parser.request().method == http::Method::Get,
            "valid GET method");
    require(parser.request().target == "/hello",
            "valid GET target");
    require(parser.request().header("host") == "example.com",
            "header lookup should be case-insensitive");
}

void testFragmentedPost()
{
    http::HttpParser parser;
    const std::string message =
        "POST /echo HTTP/1.1\r\n"
        "Content-Length: 5\r\n"
        "\r\n"
        "hello";

    http::ParseResult result = http::ParseResult::Incomplete;
    for (char character : message) {
        result = parser.feed(std::string_view(&character, 1));
        if (result == http::ParseResult::Complete) {
            break;
        }
    }

    require(result == http::ParseResult::Complete,
            "fragmented POST should complete");
    require(parser.request().body == std::vector<char>(
                {'h', 'e', 'l', 'l', 'o'}),
            "POST body should equal hello");
}

void testMalformedAndOversizedRequests()
{
    http::HttpParser missingLine;
    require(missingLine.feed("GET\r\n\r\n") == http::ParseResult::Error,
            "malformed request line");
    require(missingLine.errorStatus() == http::StatusCode::BadRequest,
            "malformed request line status");

    http::HttpParser unsupportedVersion;
    require(
        unsupportedVersion.feed("GET / HTTP/1.0\r\n\r\n") ==
            http::ParseResult::Error,
        "unsupported HTTP version");
    require(
        unsupportedVersion.errorStatus() ==
            http::StatusCode::HttpVersionNotSupported,
        "unsupported HTTP version status");

    http::HttpParser missingLength;
    require(
        missingLength.feed("POST / HTTP/1.1\r\n\r\n") ==
            http::ParseResult::Error,
        "POST should require Content-Length");
    require(missingLength.errorStatus() == http::StatusCode::LengthRequired,
            "missing Content-Length status");

    http::HttpParser oversizedBody(8192, 16384, 4);
    require(
        oversizedBody.feed(
            "POST / HTTP/1.1\r\nContent-Length: 5\r\n\r\n") ==
            http::ParseResult::Error,
        "oversized body should fail");
    require(
        oversizedBody.errorStatus() == http::StatusCode::PayloadTooLarge,
        "oversized body status");
}

void testMalformedHeadersAndLimits()
{
    http::HttpParser invalidHeader;
    require(
        invalidHeader.feed(
            "GET / HTTP/1.1\r\nBad Header: value\r\n\r\n") ==
            http::ParseResult::Error,
        "header names containing spaces should fail");

    http::HttpParser duplicateLength;
    require(
        duplicateLength.feed(
            "POST / HTTP/1.1\r\n"
            "Content-Length: 1\r\n"
            "content-length: 1\r\n"
            "\r\n") == http::ParseResult::Error,
        "duplicate Content-Length should fail");

    http::HttpParser chunked;
    require(
        chunked.feed(
            "POST / HTTP/1.1\r\n"
            "Transfer-Encoding: chunked\r\n"
            "\r\n") == http::ParseResult::Error,
        "chunked transfer encoding should fail explicitly");

    http::HttpParser oversizedHeaders(8192, 32, 1048576);
    require(
        oversizedHeaders.feed(
            "GET / HTTP/1.1\r\n"
            "X-Long-Header: 123456789012345678901234567890\r\n"
            "\r\n") == http::ParseResult::Error,
        "oversized headers should fail");
    require(
        oversizedHeaders.errorStatus() ==
            http::StatusCode::HeaderFieldsTooLarge,
        "oversized headers status");
}

} // namespace

int main()
{
    testCompleteGet();
    testFragmentedPost();
    testMalformedAndOversizedRequests();
    testMalformedHeadersAndLimits();
    std::cout << "HTTP parser unit tests passed\n";
    return 0;
}
