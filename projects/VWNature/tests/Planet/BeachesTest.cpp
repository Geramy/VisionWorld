#include "../../src/Planet/Beaches.hpp"

#include <gtest/gtest.h>

#include <cstddef>

namespace vw::nature {
namespace {

constexpr std::size_t kSide = 101;
constexpr auto kCellMetres = 32.0;

/// The sea on one half, and land that rises from it.
Grid<float> coast(float rise) {
    Grid<float> ground{kSide};
    for (std::size_t z = 0; z < kSide; ++z) {
        for (std::size_t x = 0; x < kSide; ++x) {
            const auto cells = static_cast<float>(x) - 50.0F;
            ground[ground.index(x, z)] = cells > 0.0F ? 1.0F + rise * cells : 0.5F * cells - 0.5F;
        }
    }
    return ground;
}

TEST(BeachesTest, LieFlatBesideTheSea) {
    const auto before = coast(0.4F);
    auto ground = before;
    Beaches::lay(ground, kCellMetres);
    const auto first = ground.index(51, 50);
    EXPECT_GT(ground[first], 0.0F);
    EXPECT_LT(ground[first + 1], 2.0F);
    EXPECT_LT(ground[first + 1], before[first + 1]);
    for (std::size_t cell = 0; cell < ground.size(); ++cell) {
        EXPECT_EQ(ground[cell] > 0.0F, before[cell] > 0.0F);
    }
    EXPECT_EQ(ground[first + 30], before[first + 30]);
}

TEST(BeachesTest, LeaveSteepCoastsAlone) {
    const auto before = coast(12.0F);
    auto ground = before;
    Beaches::lay(ground, kCellMetres);
    for (std::size_t cell = 0; cell < ground.size(); ++cell) {
        EXPECT_EQ(ground[cell], before[cell]);
    }
}

}  // namespace
}  // namespace vw::nature
