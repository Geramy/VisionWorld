#include <VWClientCore/World/PoseStream.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <random>

namespace vw::client {
namespace {

constexpr double kFrame = 1.0 / 90.0;

/// Somebody who nods evenly, half a metre up and down in each second.
avatar::TrackedBody body_at(double moment) {
    avatar::TrackedBody body{.yaw = 0.0F, .eyes = {0.0F, 1.5F, 0.0F}};
    const auto phase = static_cast<float>(std::sin(moment * 3.0));
    body.eyes.y += 0.1F * phase;
    body.right = avatar::TrackedHand{.wrist = {-0.3F, 1.4F + 0.2F * phase, 0.4F}};
    return body;
}

TEST(PoseStreamTest, IsSmoothAlthoughNewsIsLateAndGetsLost) {
    PoseStream stream;
    std::mt19937 random{5};
    std::uniform_real_distribution<double> late{0.0, 0.06};
    std::deque<std::pair<double, double>> under_way;
    auto next = 0.0;
    auto last = std::optional<float>{};
    auto longest = 0.0F;
    auto farthest = 0.0F;
    for (auto now = 0.0; now < 20.0; now += kFrame) {
        if (now >= next) {
            if (random() % 20 != 0) {
                under_way.emplace_back(next, next + late(random));
            }
            next += 0.1;
        }
        while (!under_way.empty() && under_way.front().second <= now) {
            stream.hear(under_way.front().first, body_at(under_way.front().first), now);
            under_way.pop_front();
        }
        stream.advance(static_cast<float>(kFrame), now);
        if (now < 2.0) {
            continue;
        }
        ASSERT_TRUE(stream.body() && stream.body()->right);
        const auto height = stream.body()->right->wrist.y;
        longest = std::max(longest, std::abs(height - last.value_or(height)));
        last = height;
        auto nearest = 1.0F;
        for (auto ago = 0.05; ago < 0.4; ago += 0.01) {
            nearest = std::min(nearest, std::abs(height - body_at(now - ago).right->wrist.y));
        }
        farthest = std::max(farthest, nearest);
    }
    // At most 0.6 m a second, and a tenth of that while it catches up.
    EXPECT_LT(longest, 0.6F * static_cast<float>(kFrame) * 1.2F);
    EXPECT_LT(farthest, 0.01F);
}

TEST(PoseStreamTest, ForgetsWhoTellsNothingMore) {
    PoseStream stream;
    stream.hear(0.0, body_at(0.0), 0.0);
    stream.advance(0.1F, 0.1);
    EXPECT_TRUE(stream.body());
    stream.advance(0.1F, 3.0);
    EXPECT_FALSE(stream.body());
}

TEST(PoseStreamTest, StrangeClocksDoNoHarm) {
    PoseStream stream;
    std::mt19937 random{9};
    std::uniform_real_distribution<double> any{-1e6, 1e6};
    for (auto now = 0.0; now < 10.0; now += kFrame) {
        stream.hear(random() % 2 == 0 ? any(random) : now - 0.05, body_at(now), now);
        stream.advance(static_cast<float>(kFrame), now);
        if (stream.body()) {
            EXPECT_TRUE(std::isfinite(stream.body()->eyes.y));
            EXPECT_NEAR(stream.body()->eyes.y, 1.5F, 0.11F);
        }
    }
    EXPECT_TRUE(stream.body());
}

TEST(PoseStreamTest, TurnsTheShortWay) {
    const auto mixed = PoseStream::mix({.yaw = 3.0F}, {.yaw = -3.0F}, 0.5F);
    EXPECT_NEAR(std::abs(std::remainder(mixed.yaw, 6.2831853F)), 3.1416F, 0.001F);
}

}  // namespace
}  // namespace vw::client
