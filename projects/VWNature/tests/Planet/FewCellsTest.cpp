#include <VWNature/Planet/FewCells.hpp>

#include <gtest/gtest.h>

#include <cstdint>

namespace vw::nature {
namespace {

void check(std::uint32_t cells, std::uint32_t every) {
    const auto value_of = [&](std::uint32_t cell) { return cell % every == 0 ? 2.5F * static_cast<float>(cell) : 1.0F; };
    const FewCells<float> few{cells, 1.0F, value_of};
    for (std::uint32_t cell = 0; cell < cells; ++cell) {
        ASSERT_EQ(few[cell], value_of(cell)) << cell << " of " << cells << ", every " << every;
    }
}

TEST(FewCellsTest, GivesBackWhatWasPutIn) {
    for (const auto cells : {1U, 63U, 64U, 65U, 1'000U}) {
        for (const auto every : {1U, 2U, 63U, 64U, 999U}) {
            check(cells, every);
        }
    }
}

TEST(FewCellsTest, TakesNone) {
    const FewCells<float> few{0, 0.0F, [](std::uint32_t) { return 1.0F; }};
    EXPECT_EQ(few[0], 0.0F);
}

}  // namespace
}  // namespace vw::nature
