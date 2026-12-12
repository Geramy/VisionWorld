#pragma once

#include <VWShared/Core/CommandLine.hpp>

#include <cstdint>
#include <string>

namespace vw::bot {

/// Which server to visit, with how many bots, for how long.
struct BotOptions {
    static constexpr const char* kUsage =
        "vw_bot [--host 127.0.0.1] [--port 7777] [--count 5] [--seconds 10, or 0 until Ctrl-C]\n"
        "       [--behaviour mixed|stand|wander|circle|jump|travel|teleport]";

    [[nodiscard]] static BotOptions from(const CommandLine& line) {
        return {line.text("host", "127.0.0.1"), line.number<std::uint16_t>("port", 7777),
                line.number<std::uint16_t>("count", 5), line.number<std::uint32_t>("seconds", 10),
                line.text("behaviour", "mixed")};
    }

    std::string host;
    std::uint16_t port;
    std::uint16_t count;
    std::uint32_t seconds;
    std::string behaviour;
};

}  // namespace vw::bot
