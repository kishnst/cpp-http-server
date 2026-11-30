#include "http/HttpResponse.hpp"

#include <sstream>

namespace http {

std::string serializeResponse(const HttpResponse& response,
                              bool includeBody)
{
    HttpResponse copy = response;
    if (copy.headers.find("Content-Length") == copy.headers.end()) {
        copy.setHeader("Content-Length", std::to_string(copy.body.size()));
    }

    std::ostringstream output;
    output << "HTTP/1.1 " << static_cast<int>(copy.status) << ' '
           << statusReason(copy.status) << "\r\n";

    for (const auto& [name, value] : copy.headers) {
        output << name << ": " << value << "\r\n";
    }
    output << "\r\n";

    if (includeBody) {
        output.write(copy.body.data(), static_cast<std::streamsize>(copy.body.size()));
    }
    return output.str();
}

HttpResponse makeTextResponse(StatusCode status,
                              std::string_view text)
{
    HttpResponse response;
    response.status = status;
    response.setHeader("Content-Type", "text/plain; charset=utf-8");
    response.setHeader("Connection", "close");
    response.body.assign(text.begin(), text.end());
    return response;
}

} // namespace http
