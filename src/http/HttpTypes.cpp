#include "http/HttpTypes.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace http {

Method parseMethod(std::string_view text)
{
    if (text == "GET") {
        return Method::Get;
    }
    if (text == "HEAD") {
        return Method::Head;
    }
    if (text == "POST") {
        return Method::Post;
    }
    return Method::Unknown;
}

std::string_view methodToString(Method method)
{
    switch (method) {
    case Method::Get:
        return "GET";
    case Method::Head:
        return "HEAD";
    case Method::Post:
        return "POST";
    case Method::Unknown:
        return "";
    }
    return "";
}

bool CaseInsensitiveLess::operator()(const std::string& left,
                                     const std::string& right) const noexcept
{
    const auto compare = [](unsigned char leftChar, unsigned char rightChar) {
        return std::tolower(leftChar) < std::tolower(rightChar);
    };
    return std::lexicographical_compare(
        left.begin(), left.end(), right.begin(), right.end(), compare);
}

std::string HttpRequest::header(std::string_view name) const
{
    const std::string key(name);
    const auto found = headers.find(key);
    if (found == headers.end()) {
        return {};
    }
    return found->second;
}

void HttpResponse::setHeader(std::string name, std::string value)
{
    headers[std::move(name)] = std::move(value);
}

std::string_view statusReason(StatusCode status)
{
    switch (status) {
    case StatusCode::Ok:
        return "OK";
    case StatusCode::BadRequest:
        return "Bad Request";
    case StatusCode::NotFound:
        return "Not Found";
    case StatusCode::MethodNotAllowed:
        return "Method Not Allowed";
    case StatusCode::LengthRequired:
        return "Length Required";
    case StatusCode::PayloadTooLarge:
        return "Content Too Large";
    case StatusCode::UriTooLong:
        return "URI Too Long";
    case StatusCode::HeaderFieldsTooLarge:
        return "Request Header Fields Too Large";
    case StatusCode::InternalServerError:
        return "Internal Server Error";
    case StatusCode::HttpVersionNotSupported:
        return "HTTP Version Not Supported";
    }
    return "Unknown";
}

} // namespace http
