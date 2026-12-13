#include <VWScanCore/Pack/PackPage.hpp>

#include <gtest/gtest.h>

namespace vw::scan {
namespace {

using Color = std::array<std::uint8_t, 4>;

Pixels plain(std::uint32_t side, Color color) {
    return {side, side, std::vector(std::size_t{side} * side, color)};
}

const Color kRed{200, 0, 0, 255};
const Color kGreen{0, 200, 0, 255};

TEST(PackPageTest, NeighboursStayApartInEveryHalvedSize) {
    PackPage page{256, true};
    for (std::uint32_t number = 0; number < 16; ++number) {
        const auto x = number % 4;
        const auto y = number / 4;
        page.paint(plain(50, (x + y) % 2 == 0 ? kRed : kGreen), PictureKind::kColor, {}, {0, x * 64, y * 64, 64, 64, false});
    }
    const auto sizes = page.sizes();
    ASSERT_EQ(sizes.size(), 9U);
    for (std::size_t level = 0; level <= 6; ++level) {
        const auto& size = sizes[level];
        const auto place = 64U >> level;
        for (std::uint32_t y = 0; y < size.height; ++y) {
            for (std::uint32_t x = 0; x < size.width; ++x) {
                ASSERT_EQ(size.points[y * size.width + x], (x / place + y / place) % 2 == 0 ? kRed : kGreen) << level;
            }
        }
    }
}

TEST(PackPageTest, TheEdgeRepeatsTheRim) {
    Pixels picture{60, 60, std::vector(3600, kRed)};
    for (std::uint32_t y = 0; y < 60; ++y) {
        picture.points[y * 60] = kGreen;
    }
    PackPage page{128, true};
    page.paint(picture, PictureKind::kColor, {}, {0, 64, 0, 64, 64, false});
    const auto whole = page.sizes().front();
    for (const std::uint32_t y : {0U, 1U, 2U, 40U, 63U}) {
        for (const std::uint32_t x : {64U, 65U, 66U}) {
            EXPECT_EQ(whole.points[y * 128 + x], kGreen) << x << " " << y;
        }
        EXPECT_EQ(whole.points[y * 128 + 67], kRed);
        EXPECT_EQ(whole.points[y * 128 + 127], kRed);
        EXPECT_EQ(whole.points[y * 128 + 63], (Color{0, 0, 0, 0}));
    }
}

TEST(PackPageTest, TakesOnlyWhatIsUsed) {
    Pixels picture = plain(100, kRed);
    for (std::uint32_t y = 50; y < 100; ++y) {
        for (std::uint32_t x = 50; x < 100; ++x) {
            picture.points[y * 100 + x] = kGreen;
        }
    }
    PackPage page{128, true};
    page.paint(picture, PictureKind::kColor, {{0.5F, 0.5F}, {1.0F, 1.0F}}, {0, 0, 0, 128, 128, true});
    const auto sizes = page.sizes();
    EXPECT_EQ(sizes.back().points.front(), kGreen);
}

TEST(PackPageTest, MixesLightAndNotNumbers) {
    Pixels board = plain(256, {0, 0, 0, 255});
    for (std::uint32_t i = 0; i < 256 * 256; ++i) {
        if ((i + i / 256) % 2 == 0) {
            board.points[i] = {255, 255, 255, 255};
        }
    }
    PackPage page{128, true};
    page.paint(board, PictureKind::kColor, {}, {0, 0, 0, 128, 128, true});
    EXPECT_EQ(page.sizes().front().points[777], (Color{188, 188, 188, 255}));
}

TEST(PackPageTest, ClearPointsDoNotDyeTheOthers) {
    Pixels board = plain(256, kRed);
    for (std::uint32_t i = 0; i < 256 * 256; i += 2) {
        board.points[i] = {255, 255, 255, 0};
    }
    PackPage page{128, true};
    page.paint(board, PictureKind::kColor, {}, {0, 0, 0, 128, 128, true});
    const auto point = page.sizes().front().points[777];
    EXPECT_EQ(point, (Color{200, 0, 0, 128}));
}

TEST(PackPageTest, ASlopeKeepsItsTwoNumbersApart) {
    PackPage page{128, false};
    page.paint(plain(10, {100, 150, 230, 255}), PictureKind::kSlope, {}, {0, 0, 0, 128, 128, true});
    EXPECT_EQ(page.sizes()[3].points[5], (Color{100, 100, 100, 150}));
}

}  // namespace
}  // namespace vw::scan
