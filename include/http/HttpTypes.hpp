#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace http {

enum class Method {
    Get,
    Head,
    Post,
    Unknown,
};

[[nodiscard]] Method parseMethod(std::string_view text);
[[nodiscard]] std::string_view methodToString(Method method);

struct CaseInsensitiveLess {
    [[nodiscard]] bool operator()(const std::string& left,
                                  const std::string& right) const noexcept;
};

using HeaderMap = std::map<std::string, std::string, CaseInsensitiveLess>;

struct HttpRequest {
    Method method = Method::Unknown;
    std::string target;
    std::string version = "HTTP/1.1";
    HeaderMap headers;
    std::vector<char> body;

    [[nodiscard]] std::string header(std::string_view name) const;
};

enum class StatusCode {
    Ok = 200,
    BadRequest = 400,
    NotFound = 404,
    MethodNotAllowed = 405,
    LengthRequired = 411,
    PayloadTooLarge = 413,
    UriTooLong = 414,
    HeaderFieldsTooLarge = 431,
    InternalServerError = 500,
    HttpVersionNotSupported = 505,
};

struct HttpResponse {
    StatusCode status = StatusCode::Ok;
    HeaderMap headers;
    std::vector<char> body;

    void setHeader(std::string name, std::string value);
};

[[nodiscard]] std::string_view statusReason(StatusCode status);

} // namespace http
