#pragma once

#include "http/HttpTypes.hpp"

#include <string>

namespace http {

std::string serializeResponse(const HttpResponse& response,
                              bool includeBody);

HttpResponse makeTextResponse(StatusCode status,
                              std::string_view text);

} // namespace http
