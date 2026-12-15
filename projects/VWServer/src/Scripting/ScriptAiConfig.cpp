#include <VWServer/Scripting/ScriptAiConfig.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string_view>

namespace vw::server {
namespace {

std::string trim(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == '\r' || s.front() == '\n')) {
        s.remove_prefix(1);
    }
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n')) {
        s.remove_suffix(1);
    }
    return std::string{s};
}

std::string read_file_trimmed(const std::string& path) {
    if (path.empty()) { return {}; }
    std::ifstream in(path, std::ios::binary);
    if (!in) { return {}; }
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return trim(text);
}

}  // namespace

ScriptAiConfig ScriptAiConfig::from_environment() {
    ScriptAiConfig cfg;
    if (const char* url = std::getenv("VW_AI_URL"); url != nullptr && *url != '\0') {
        cfg.endpoint = url;
    }
    if (const char* model = std::getenv("VW_AI_MODEL"); model != nullptr && *model != '\0') {
        cfg.model = model;
    }
    if (const char* token_path = std::getenv("VW_AI_TOKEN_FILE"); token_path != nullptr && *token_path != '\0') {
        cfg.token_file = token_path;
        return cfg;
    }
    std::error_code ec;
    if (std::filesystem::exists("/etc/vision-world/ai-token", ec)) {
        cfg.token_file = "/etc/vision-world/ai-token";
        return cfg;
    }
    if (const char* home = std::getenv("HOME"); home != nullptr && *home != '\0') {
        const auto dev_token = std::filesystem::path{home} / ".config/vision-world/nexus-projects-api.token";
        if (std::filesystem::exists(dev_token, ec)) {
            cfg.token_file = dev_token.string();
        }
    }
    return cfg;
}

std::string ScriptAiConfig::resolve_token() const {
    if (!api_token.empty()) { return trim(api_token); }
    return read_file_trimmed(token_file);
}

}  // namespace vw::server
