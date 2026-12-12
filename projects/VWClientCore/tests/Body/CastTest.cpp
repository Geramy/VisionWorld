#include <VWClientCore/Body/Cast.hpp>

#include <gtest/gtest.h>

#include <array>

namespace vw::client {
namespace {

constexpr std::array kNames{"ada", "ben", "chen", "dora", "emi"};
constexpr std::uint64_t kPlayers = 5000;

Cast cast_of(const auto& names) {
    Cast cast;
    for (const auto* name : names) {
        cast.add(name);
    }
    return cast;
}

TEST(CastTest, EverybodyIsPickedAboutAsOften) {
    const auto cast = cast_of(kNames);
    std::array<int, kNames.size()> picked{};
    for (std::uint64_t player = 1; player <= kPlayers; ++player) {
        ++picked[cast.pick(PlayerId{player})];
    }
    for (const auto count : picked) {
        EXPECT_NEAR(count, 1000, 150);
    }
}

TEST(CastTest, OrderDoesNotMatter) {
    constexpr std::array kOther{"emi", "chen", "ada", "dora", "ben"};
    const auto cast = cast_of(kNames);
    const auto other = cast_of(kOther);
    for (std::uint64_t player = 1; player <= kPlayers; ++player) {
        EXPECT_STREQ(kNames[cast.pick(PlayerId{player})], kOther[other.pick(PlayerId{player})]);
    }
}

TEST(CastTest, NobodyChangesWhenSomeoneJoinsUnlessIntoThem) {
    auto cast = cast_of(kNames);
    const auto before = cast;
    cast.add("farid");
    for (std::uint64_t player = 1; player <= kPlayers; ++player) {
        const auto now = cast.pick(PlayerId{player});
        EXPECT_TRUE(now == before.pick(PlayerId{player}) || now == kNames.size());
    }
}

}  // namespace
}  // namespace vw::client
