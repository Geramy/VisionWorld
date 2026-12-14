#pragma once

#include <VWServer/Scripting/ScriptAiConfig.hpp>

#include <functional>
#include <string>
#include <string_view>

namespace vw::server {

/// Result of one OpenAI-compatible HTTP(S) POST call.
struct ScriptAiHttpResult {
    int status_code = 0;
    std::string body;
    std::string error;

    [[nodiscard]] bool is_ok() const { return error.empty() && status_code >= 200 && status_code < 300; }
};

using ScriptAiPostFn = std::function<ScriptAiHttpResult(const ScriptAiConfig&, std::string_view)>;

/// Server-side TLS-verified HTTPS POST transport for OpenAI-compatible chat completion APIs.
class ScriptAiTransport {
public:
    struct ParsedUrl {
        bool is_https = true;
        std::string host;
        std::string port;
        std::string path;
    };

    [[nodiscard]] static bool parse_url(std::string_view url, ParsedUrl& out);
    [[nodiscard]] static ScriptAiHttpResult post_json(const ScriptAiConfig& config,
                                                      std::string_view request_json);
};

}  // namespace vw::server
