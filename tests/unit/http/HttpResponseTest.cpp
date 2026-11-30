#include "http/HttpResponse.hpp"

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

} // namespace

int main()
{
    http::HttpResponse response = http::makeTextResponse(
        http::StatusCode::Ok, "hello");

    const std::string serialized =
        http::serializeResponse(response, true);
    require(serialized.find("HTTP/1.1 200 OK\r\n") == 0,
            "response should have a valid status line");
    require(serialized.find("Content-Length: 5\r\n") != std::string::npos,
            "response should have Content-Length");
    require(serialized.find("\r\n\r\nhello") != std::string::npos,
            "response should separate headers and body with CRLF");

    const std::string head =
        http::serializeResponse(response, false);
    require(head.find("\r\n\r\nhello") == std::string::npos,
            "HEAD response should not include body");
    require(head.find("Content-Length: 5\r\n") != std::string::npos,
            "HEAD response should retain representation length");

    std::cout << "HTTP response unit tests passed\n";
    return 0;
}
