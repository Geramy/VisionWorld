#include <VWNature/Planet/Places.hpp>
#include <VWNature/Planet/Rings.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace vw::nature {
namespace {

/// Different in every cell.
std::vector<float> rough_values(const Rings& rings) {
    std::vector<float> values;
    for (std::uint32_t cell = 0; cell < rings.cells(); ++cell) {
        values.push_back(static_cast<float>(cell * 7'919 % 1'000));
    }
    return values;
}

TEST(RingsTest, CellsAreNearlyEqual) {
    const Rings rings{64};
    // The surface of a ball of radius 1, shared by all cells of a quarter's width squared.
    const auto width = 1.5707963267948966 / 64.0;
    EXPECT_NEAR(rings.cells() * width * width, 12.566370614359172, 0.01);
}

TEST(RingsTest, GoesThroughTheMiddleOfEveryCell) {
    const Rings rings{32};
    const auto values = rough_values(rings);
    for (std::uint32_t cell = 0; cell < rings.cells(); ++cell) {
        EXPECT_NEAR(rings.around(rings.direction_of(cell)).of(values), values[cell], 1.0e-3);
    }
}

TEST(RingsTest, HasNoStepsAnywhere) {
    const Rings rings{32};
    const auto values = rough_values(rings);
    // Around the planet across the start of the rings, and from near one pole to the other.
    constexpr auto kSteps = 200'000;
    const auto expect_no_step = [&](const auto& direction_after) {
        auto last = rings.around(direction_after(0.0)).of(values);
        for (auto i = 1; i <= kSteps; ++i) {
            const auto next = rings.around(direction_after(static_cast<double>(i) / kSteps)).of(values);
            ASSERT_LT(std::abs(next - last), 3.0) << i;
            last = next;
        }
    };
    expect_no_step([](double part) { return Places::direction_at(12.3, 360.0 * part - 180.0); });
    expect_no_step([](double part) { return Places::direction_at(88.0 - 176.0 * part, 33.3); });
    expect_no_step([](double part) { return Places::direction_at(88.0 - 176.0 * part, 0.0); });
}

TEST(RingsTest, NeverGoesBeyondWhatIsThere) {
    const Rings rings{16};
    std::vector<float> values(rings.cells(), 1.0F);
    for (std::uint32_t cell = 0; cell < rings.cells(); cell += 3) {
        values[cell] = 1'000.0F;
    }
    for (auto i = 0; i < 20'000; ++i) {
        const auto value = rings.around(Places::direction_at(89.9 - i * 0.00899, i * 0.018 - 180.0)).of(values);
        EXPECT_GE(value, 1.0);
        EXPECT_LE(value, 1'000.0);
    }
}

}  // namespace
}  // namespace vw::nature
