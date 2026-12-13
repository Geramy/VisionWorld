#pragma once

#include <VWBot/Crowd/Showcase.hpp>
#include <VWShared/Core/CommandLine.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace vw::bot {

/// Which server to visit, with how many bots, for how long.
struct BotOptions {
    static constexpr const char* kUsage =
        "vw_bot [--host 127.0.0.1] [--port 7777] [--count 5] [--seconds 10, or 0 until Ctrl-C]\n"
        "       [--behaviour mixed|stand|show|wander|circle|jump|travel|teleport]\n"
        "       [--hands mixed|off|wave|talk|point]\n"
        "       [--people Grace,Alan: who they are, which only vw_trusting_server believes]\n"
        "       [--agree-after 0, or seconds until they agree to be friends]\n"
        "       [--answer-after 0, or seconds until the nearest one answers a message]\n"
        "       [--echo-after 0, or seconds until people hear again what they said]\n"
        "       [--min-updates 80] percent of the server's, less on a bad link";

    [[nodiscard]] static BotOptions from(const CommandLine& line) {
        const auto people = names_in(line.text("people", ""));
        const auto count = static_cast<std::uint16_t>(people.empty() ? 5 : people.size());
        return {line.text("host", "127.0.0.1"),
                line.number<std::uint16_t>("port", 7777),
                line.number<std::uint16_t>("count", count),
                line.number<std::uint32_t>("seconds", 10),
                line.text("behaviour", "mixed"),
                line.text("hands", "mixed"),
                people,
                std::chrono::seconds{line.number<std::uint32_t>("agree-after", 0)},
                std::chrono::seconds{line.number<std::uint32_t>("answer-after", 0)},
                std::chrono::seconds{line.number<std::uint32_t>("echo-after", 0)},
                line.number<std::uint8_t>("min-updates", 80)};
    }

    /// Bots count from 0.
    [[nodiscard]] std::string name_of(std::size_t bot) const {
        return bot < people.size() ? people[bot] : "Bot " + std::to_string(bot + 1);
    }
    /// Empty for a guest.
    [[nodiscard]] std::string person_of(std::size_t bot) const {
        return bot < people.size() ? people[bot] : "";
    }

    /// What it has to look like. Empty when that does not matter.
    [[nodiscard]] std::optional<avatar::AvatarLook> look_of(std::uint32_t bot) const {
        return behaviour == "show" ? Showcase::look(bot) : std::nullopt;
    }

    std::string host;
    std::uint16_t port;
    std::uint16_t count;
    std::uint32_t seconds;
    std::string behaviour;
    /// See HandActor.
    std::string hands;
    std::vector<std::string> people;
    std::chrono::seconds agree_after;
    std::chrono::seconds answer_after;
    std::chrono::seconds echo_after;
    std::uint8_t min_updates_percent;

private:
    [[nodiscard]] static std::vector<std::string> names_in(const std::string& list) {
        std::vector<std::string> names;
        std::istringstream rest{list};
        for (std::string name; std::getline(rest, name, ',');) {
            if (!name.empty()) {
                names.push_back(name);
            }
        }
        return names;
    }
};

}  // namespace vw::bot
