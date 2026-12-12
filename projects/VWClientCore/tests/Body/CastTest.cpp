#include <VWClientCore/Body/Cast.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <set>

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
    auto cast = cast_of(kNames);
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
    auto cast = cast_of(kNames);
    auto other = cast_of(kOther);
    for (std::uint64_t player = 1; player <= kPlayers; ++player) {
        EXPECT_STREQ(kNames[cast.pick(PlayerId{player})], kOther[other.pick(PlayerId{player})]);
    }
}

TEST(CastTest, PlayersInARowLookDifferent) {
    auto cast = cast_of(kNames);
    for (std::uint64_t first = 0; first < kPlayers; first += PlayerRound::kSeats) {
        std::set<std::size_t> looks;
        for (std::uint64_t place = 0; place < kNames.size(); ++place) {
            looks.insert(cast.pick(PlayerId{first + place}));
        }
        EXPECT_EQ(looks.size(), kNames.size()) << "from player " << first;
    }
}

TEST(CastTest, MostKeepTheirLookWhenSomeoneJoins) {
    auto cast = cast_of(kNames);
    auto before = cast;
    cast.add("farid");
    std::uint64_t kept = 0;
    for (std::uint64_t player = 1; player <= kPlayers; ++player) {
        kept += cast.pick(PlayerId{player}) == before.pick(PlayerId{player}) ? 1 : 0;
    }
    EXPECT_GT(kept, kPlayers / 2);
}

TEST(CastTest, TheSameLookComesInOtherColorsInTheNextRound) {
    constexpr std::size_t kDyes = 5;
    auto cast = cast_of(kNames);
    const auto wears = [&](std::uint64_t player) { return cast.outfit(PlayerId{player}).pick(0, kDyes); };
    for (std::uint64_t player = 0; player < (kDyes - 1) * PlayerRound::kSeats; ++player) {
        const auto next_round = (player / PlayerRound::kSeats + 1) * PlayerRound::kSeats;
        for (auto other = next_round; other < next_round + PlayerRound::kSeats; ++other) {
            if (cast.pick(PlayerId{player}) == cast.pick(PlayerId{other})) {
                EXPECT_NE(wears(player), wears(other)) << player << " and " << other;
            }
        }
    }
}

}  // namespace
}  // namespace vw::client
