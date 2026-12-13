#include "SmallPlan.hpp"

#include <VWNature/Planet/Channels.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace vw::nature {
namespace {

TEST(ChannelsTest, WaterNeverRises) {
    const auto plan = SmallPlan::make();
    const Channels channels{plan, LakeLevels{plan}};
    auto flowing = 0;
    for (std::uint32_t cell = 0; cell < plan.rings.cells(); ++cell) {
        const auto below = channels.below(cell);
        if (channels.is_land(cell) && below != cell) {
            ++flowing;
            EXPECT_GE(channels.level(cell), channels.level(below));
        }
    }
    EXPECT_GT(flowing, 100);
}

TEST(ChannelsTest, WaterCrossesBordersOnlyInChannels) {
    const auto plan = SmallPlan::make();
    const Channels channels{plan, LakeLevels{plan}};
    for (std::uint32_t cell = 0; cell < plan.rings.cells(); ++cell) {
        if (channels.is_land(cell) && !channels.is_channel(cell) && channels.is_land(channels.below(cell))) {
            EXPECT_EQ(channels.area(cell), channels.area(channels.below(cell)));
        }
    }
}

TEST(ChannelsTest, KnowsAllCellsOfAnArea) {
    const auto plan = SmallPlan::make();
    const Channels channels{plan, LakeLevels{plan}};
    for (std::uint32_t cell = 0; cell < plan.rings.cells(); cell += 37) {
        const auto area = channels.area(cell);
        if (area == Channels::kNoArea) {
            continue;
        }
        std::size_t count = 0;
        for (std::uint32_t other = 0; other < plan.rings.cells(); ++other) {
            count += channels.area(other) == area ? 1 : 0;
        }
        const auto cells = channels.cells_of(area);
        EXPECT_EQ(cells.size(), count);
        EXPECT_NE(std::find(cells.begin(), cells.end(), cell), cells.end());
    }
}

}  // namespace
}  // namespace vw::nature
