#include <VWClientCore/Body/Outfit.hpp>

#include <gtest/gtest.h>

#include <array>

namespace vw::client {
namespace {

constexpr std::size_t kDyes = 5;
constexpr std::uint64_t kLook = 42;

TEST(OutfitTest, EveryDyeIsWornAboutAsOften) {
    std::array<int, kDyes> worn{};
    for (std::uint64_t player = 1; player <= 5000; ++player) {
        ++worn[Outfit{PlayerId{player}, kLook}.pick(1, kDyes)];
    }
    for (const auto count : worn) {
        EXPECT_NEAR(count, 1000, 200);
    }
}

TEST(OutfitTest, PiecesAreDyedApartFromEachOther) {
    int same = 0;
    for (std::uint64_t player = 1; player <= 5000; ++player) {
        const Outfit outfit{PlayerId{player}, kLook};
        same += outfit.pick(1, kDyes) == outfit.pick(2, kDyes) ? 1 : 0;
    }
    EXPECT_NEAR(same, 1000, 200);
}

TEST(OutfitTest, IsTheSameOnEveryDeviceAndInEveryVersion) {
    static_assert(Outfit{PlayerId{7}, kLook}.pick(1, 1000) == 317);
}

}  // namespace
}  // namespace vw::client
