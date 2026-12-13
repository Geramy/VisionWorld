#include "../World/Cities.hpp"

#include <VWServer/Neighbours/NeighbourPicker.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <iostream>
#include <map>
#include <numbers>
#include <random>

namespace vw::server {
namespace {

using Candidate = NeighbourPicker::Candidate;
using Pair = NeighbourPicker::Pair;

constexpr auto kAnyone = [](PlayerId, PlayerId) { return true; };

Candidate at(std::uint64_t player, float x, bool may_speak = true) {
    return {PlayerId{player}, moved_by(kCities.place(0, 0, {1'000, 0, 0}), wire::Vec3{x, 0, 0}),
            may_speak};
}

Pair pair(std::uint64_t one, std::uint64_t other) { return {PlayerId{one}, PlayerId{other}}; }

std::map<PlayerId, std::size_t> count_links(const NeighbourPicker::Pairs& pairs) {
    std::map<PlayerId, std::size_t> links;
    for (const auto& [one, other] : pairs) {
        ++links[one];
        ++links[other];
    }
    return links;
}

TEST(NeighbourPickerTest, LinksThoseWhoAreNearAlsoAcrossBorders) {
    NeighbourPicker picker;
    // The border between two cities lies between 1 and 2.
    const std::vector crowd{at(1, 0), at(2, 39), at(3, 100)};
    EXPECT_EQ(picker.pick(crowd, kAnyone), NeighbourPicker::Pairs{pair(1, 2)});
}

TEST(NeighbourPickerTest, WhoSpeaksComesFirstWhenThereAreTooMany) {
    NeighbourPicker picker;
    // Nine stand around one, each a metre farther away than the last.
    std::vector<Candidate> crowd{at(1, 0, false)};
    for (std::uint64_t player = 2; player <= 10; ++player) {
        const auto metres = 18.0F + static_cast<float>(player);
        const auto angle = static_cast<float>(player) * 2.0F * std::numbers::pi_v<float> / 9.0F;
        crowd.push_back(at(player, metres * std::cos(angle), false));
        crowd.back().position =
            moved_by(crowd.back().position, wire::Vec3{0, 0, metres * std::sin(angle)});
    }
    EXPECT_FALSE(picker.pick(crowd, kAnyone).contains(pair(1, 10)));
    crowd.back().may_speak = true;
    EXPECT_TRUE(picker.pick(crowd, kAnyone).contains(pair(1, 10)));
}

TEST(NeighbourPickerTest, KeepsALinkALittleLonger) {
    NeighbourPicker picker;
    const auto linked_at = [&](float metres) {
        return !picker.pick(std::vector{at(1, 0), at(2, metres)}, kAnyone).empty();
    };
    EXPECT_FALSE(linked_at(45));
    EXPECT_TRUE(linked_at(39));
    EXPECT_TRUE(linked_at(54));
    EXPECT_FALSE(linked_at(56));
    EXPECT_FALSE(linked_at(45));
}

TEST(NeighbourPickerTest, WhoMayNotMeetIsCutOffAtOnce) {
    NeighbourPicker picker;
    const std::vector crowd{at(1, 0), at(2, 1), at(3, 2)};
    EXPECT_EQ(picker.pick(crowd, kAnyone).size(), 3U);
    const auto& pairs = picker.pick(crowd, [](PlayerId one, PlayerId other) {
        return Pair{std::minmax(one, other)} != pair(1, 2);
    });
    EXPECT_EQ(pairs, (NeighbourPicker::Pairs{pair(1, 3), pair(2, 3)}));
}

TEST(NeighbourPickerTest, ACrowdStaysWithinTheLimitAndTheNearestComeFirst) {
    std::mt19937 random{5};
    std::uniform_real_distribution<float> place{0.0F, 30.0F};
    std::vector<Candidate> crowd;
    for (std::uint64_t player = 1; player <= 256; ++player) {
        crowd.push_back(at(player, place(random)));
        crowd.back().position = moved_by(crowd.back().position, wire::Vec3{0, 0, place(random)});
    }
    // Two who stand together, whoever else is around.
    crowd[1].position = moved_by(crowd[0].position, wire::Vec3{0.01F, 0, 0});

    NeighbourPicker picker;
    const auto started = std::chrono::steady_clock::now();
    const auto pairs = picker.pick(crowd, kAnyone);
    const std::chrono::duration<double, std::milli> took = std::chrono::steady_clock::now() - started;
    std::cout << "256 people within 30 m: " << took.count() << " ms\n";

    EXPECT_TRUE(pairs.contains(pair(1, 2)));
    const auto links = count_links(pairs);
    EXPECT_EQ(links.size(), crowd.size());
    for (const auto& [player, count] : links) {
        EXPECT_LE(count, net::Neighbour::kMost);
    }
}

TEST(NeighbourPickerTest, SmallStepsDoNotChangeTheLinksAllTheTime) {
    std::mt19937 random{5};
    std::uniform_real_distribution<float> place{0.0F, 30.0F};
    std::uniform_real_distribution<float> step{-0.5F, 0.5F};
    std::vector<Candidate> home;
    for (std::uint64_t player = 1; player <= 40; ++player) {
        home.push_back(at(player, place(random)));
        home.back().position = moved_by(home.back().position, wire::Vec3{0, 0, place(random)});
    }
    NeighbourPicker picker;
    auto before = picker.pick(home, kAnyone);
    std::size_t changes = 0;
    for (int round = 0; round < 100; ++round) {
        auto moved = home;
        for (auto& one : moved) {
            one.position = moved_by(one.position, wire::Vec3{step(random), 0, step(random)});
        }
        const auto after = picker.pick(moved, kAnyone);
        for (const auto& linked : before) {
            changes += after.contains(linked) ? 0 : 1;
        }
        before = after;
    }
    EXPECT_LT(changes, 10U) << "of " << before.size() << " links in 100 rounds";
}

}  // namespace
}  // namespace vw::server
