#pragma once

#include <VWBot/Crowd/BotReport.hpp>

#include <cstddef>
#include <vector>

namespace vw::bot {

/// What happened to all the bots together.
class CrowdReport {
public:
    /// One line for each bot. True when none had a problem. `others_expected` is how
    /// many other players each should have been able to see.
    [[nodiscard]] static bool print(const std::vector<BotReport>& reports,
                                    std::size_t others_expected);
};

}  // namespace vw::bot
