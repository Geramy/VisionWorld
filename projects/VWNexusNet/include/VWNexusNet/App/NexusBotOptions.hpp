#pragma once

#include <VWBot/App/BotOptions.hpp>
#include <VWNexusNet/Desk/DeskSettings.hpp>
#include <VWNexusNet/Net/NetworkSettings.hpp>

#include <filesystem>
#include <string>

namespace vw::nexus {

/// Bots that start as a new app does: with a desk to ask and nothing else.
struct NexusBotOptions {
    static constexpr const char* kUsage =
        "vw_bot_nexus --desk host[:8443] --desk-key key --data directory for its identity\n"
        "       [--count 5] [--seconds 10, or 0 until Ctrl-C]\n"
        "       [--behaviour mixed|stand|show|wander|circle|travel|teleport]";

    [[nodiscard]] static NexusBotOptions from(const CommandLine& line) {
        return {bot::BotOptions::from(line),
                DeskSettings::from(line.text("desk", ""), line.text("desk-key", "")),
                line.text("data", "."), NetworkSettings::from(line)};
    }

    bot::BotOptions crowd;
    DeskSettings desk;
    std::filesystem::path data;
    NetworkSettings network;
};

}  // namespace vw::nexus
