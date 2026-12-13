#pragma once

#include <VWBot/Land/LandReport.hpp>
#include <VWBot/Things/ThingArrival.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace vw::bot {

/// What happened to one bot, and whether that is what should have happened.
struct BotReport {
    /// What went wrong, or nothing. `others_expected` is how many other players
    /// the bot should have been able to see.
    [[nodiscard]] std::optional<std::string> problem(std::size_t others_expected) const;

    std::string name;
    bool breaks_rules = false;
    bool joined = false;
    double seconds_in_world = 0.0;
    /// How many pictures of the world the server made in that time, and how many of them
    /// were news to this bot.
    std::uint64_t pictures_made = 0;
    std::uint64_t updates = 0;
    std::uint32_t corrections = 0;
    std::size_t most_others_seen = 0;
    double average_age_ticks = 0.0;
    std::uint64_t received_bytes = 0;
    LandReport land{};
    /// Between a cloud in this bot's sky and in the first one's, at one moment.
    double sky_metres_apart = 0.0;
    /// Of the pictures that the server made, the bot needs this share.
    double min_update_share = 0.8;
    ThingArrival things{};
};

}  // namespace vw::bot
