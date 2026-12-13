#include <VWBot/Crowd/BotReport.hpp>

#include <VWBot/Weather/SkyCheck.hpp>

namespace vw::bot {

std::optional<std::string> BotReport::problem(std::size_t others_expected) const {
    if (!joined) {
        return "was never let in";
    }
    const auto updates_due = seconds_in_world * tick_rate_hz;
    if (static_cast<double>(updates) < updates_due * min_update_share) {
        return "got " + std::to_string(updates) + " updates where about " +
               std::to_string(static_cast<std::uint64_t>(updates_due)) + " were due";
    }
    if (most_others_seen < others_expected) {
        return "saw " + std::to_string(most_others_seen) + " others instead of " +
               std::to_string(others_expected);
    }
    if (breaks_rules && corrections == 0) {
        return "cheated and the server let it";
    }
    if (!breaks_rules && corrections > 0) {
        return "was moved back " + std::to_string(corrections) + " times without cheating";
    }
    if (sky_metres_apart > SkyCheck::kMaxMetresApart) {
        return "sees the clouds " + std::to_string(sky_metres_apart) + " m from where others do";
    }
    // A cheater stands where it never was, so land need not be there.
    return breaks_rules ? std::nullopt : land.problem();
}

}  // namespace vw::bot
