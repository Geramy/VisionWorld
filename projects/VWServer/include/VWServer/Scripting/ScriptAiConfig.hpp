#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace vw::server {

/// Server-side configuration for the in-world Luau AI script helper.
/// Tokens live strictly on the server (0600 file owned by the service user) and are never sent to
/// clients or written to logs.
struct ScriptAiConfig {
    std::string endpoint = "https://api.nexus-projects.ai/v1/chat/completions";
    std::string model = "qwen4-35b-a3b";
    std::string token_file{};
    std::string api_token{};
    int connect_timeout_seconds = 5;
    int total_timeout_seconds = 45;
    std::size_t max_response_bytes = 128 * 1024;
    int max_tool_rounds = 4;
    std::uint32_t max_requests_per_hour = 30;

    /// Loads config from environment (`VW_AI_URL`, `VW_AI_MODEL`, `VW_AI_TOKEN_FILE`) and falls
    /// back to `/etc/vision-world/ai-token` or `$HOME/.config/vision-world/nexus-projects-api.token`.
    [[nodiscard]] static ScriptAiConfig from_environment();

    /// Reads and trims the bearer token from `token_file` if `api_token` is empty.
    [[nodiscard]] std::string resolve_token() const;
};

}  // namespace vw::server
