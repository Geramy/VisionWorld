#include "Cities.hpp"

#include <VWServer/World/CrowdMap.hpp>

#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <random>

namespace vw::server {
namespace {

const wire::WorldPosition kCorner = kCities.place(-1, 0, {1023.5F, 0, 0.5F});

TEST(CrowdMapTest, FindsTheSameAsALookAtEverybody) {
    SessionTable sessions;
    std::mt19937 dice{1};
    std::uniform_real_distribution<float> metres{-20.0F, 20.0F};
    const auto somewhere = [&] { return moved_by(kCorner, {metres(dice), metres(dice), metres(dice)}); };
    for (std::uint32_t i = 1; i <= 200; ++i) {
        sessions.join(PeerId{i}, "p", somewhere(), {});
    }
    for (std::uint32_t i = 1; i <= 200; i += 2) {
        auto& session = *sessions.find(PeerId{i});
        session.put_at(somewhere(), 0, {});
        sessions.has_moved(session);
    }
    for (std::uint32_t i = 1; i <= 200; i += 5) {
        sessions.leave(PeerId{i});
    }
    for (int i = 0; i < 100; ++i) {
        const auto place = somewhere();
        for (const auto reach : {1.0F, 6.5F}) {
            auto expected = 0U;
            for (const auto& [peer, session] : sessions) {
                const auto way = offset_between(place, session.avatar().position());
                expected += std::hypot(way.x(), way.z()) < reach && std::abs(way.y()) < reach + 4.0F ? 1U : 0U;
            }
            EXPECT_EQ(sessions.crowd().near(place, reach).size(), expected);
        }
    }
}

}  // namespace
}  // namespace vw::server
