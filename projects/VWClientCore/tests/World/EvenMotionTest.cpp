#include "Cities.hpp"

#include <VWClientCore/World/AvatarMotion.hpp>
#include <VWClientCore/World/OtherPlayers.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>
#include <optional>
#include <random>
#include <span>
#include <vector>

namespace vw::client {
namespace {

constexpr std::uint16_t kTicksPerSecond = 30;
constexpr std::uint32_t kTicks = 30 * kTicksPerSecond;
constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr float kMetresPerSecond = 1.4F;
/// So little from one frame to the next that a walk looks even, also round sharp corners.
constexpr float kMaxChangeOfSpeed = 0.7F;
const wire::WorldPosition kOrigin = kCities.place(0, 0, {512, 0, 512});

/// How the network treats the picture of one tick. Empty when it loses it.
using Network = std::function<std::optional<double>(std::uint32_t tick, double chance)>;

/// What the eye sees of three people who walk without a rest and turn sharply. The server
/// sends them every tick, every second and every fourth.
class EvenMotionTest : public testing::Test {
protected:
    struct Datagram {
        double arrives;
        std::uint32_t tick;
        std::vector<wire::AvatarState> avatars;
    };

    /// The same on every computer, unlike the distributions of the standard library.
    double chance() { return static_cast<double>(random_()) / static_cast<double>(std::mt19937::max()); }

    void walk(std::uint32_t tick) {
        for (std::size_t i = 0; i < places_.size(); ++i) {
            if (tick % 60 == i * 20) {
                headings_[i] += static_cast<float>((0.4 + 0.6 * chance()) * std::numbers::pi);
            }
            // Their moves do not cover the same time as a tick of the server.
            const auto metres = kMetresPerSecond * static_cast<float>(0.7 + 0.6 * chance()) / kTicksPerSecond;
            const wire::Vec3 step{metres * std::cos(headings_[i]), 0, metres * std::sin(headings_[i])};
            places_[i] = moved_by(places_[i], step);
        }
    }

    std::vector<Datagram> send(const Network& network) {
        std::vector<Datagram> sent;
        for (std::uint32_t tick = 1; tick <= kTicks; ++tick) {
            walk(tick);
            std::vector<wire::AvatarState> avatars;
            for (std::uint32_t i = 0; i < places_.size(); ++i) {
                if (tick % (1U << i) == 0) {
                    const wire::Vec3 velocity{kMetresPerSecond * std::cos(headings_[i]), 0,
                                              kMetresPerSecond * std::sin(headings_[i])};
                    avatars.push_back({i + 2, tick, places_[i], velocity, 0, 1});
                }
            }
            if (const auto late = network(tick, chance())) {
                sent.push_back({static_cast<double>(tick) / kTicksPerSecond + *late, tick, avatars});
            }
        }
        std::ranges::stable_sort(sent, {}, &Datagram::arrives);
        return sent;
    }

    void show(const Network& network) {
        const auto sent = send(network);
        OtherPlayers others;
        AvatarMotion motion;
        std::uint32_t newest = 0;
        auto next = sent.begin();
        for (int frame = 0; frame < static_cast<int>(kTicks) * 3; ++frame) {
            for (; next != sent.end() && next->arrives <= frame * double{kFrameSeconds}; ++next) {
                if (next->tick > newest) {
                    newest = next->tick;
                    others.advance_to(newest, kTicksPerSecond);
                }
                others.heard_of(next->avatars, PlayerId{1}, next->tick);
                AvatarSnapshot snapshot{1, newest, kTicksPerSecond, kOrigin};
                for (const auto& [player, avatar] : others.in_view()) {
                    snapshot.avatars.push_back(avatar);
                }
                snapshot.sightings = others.recent();
                motion.add(snapshot, Scene{kOrigin});
            }
            motion.advance(kFrameSeconds);
            look(motion.poses(), frame * double{kFrameSeconds});
        }
    }

    void look(std::span<const AvatarPose> poses, double seconds) {
        std::vector<wire::Vec3> seen;
        std::vector<wire::Vec3> speeds;
        for (std::size_t i = 0; i < poses.size(); ++i) {
            const auto& at = poses[i].offset;
            seen.push_back(at);
            if (seen_.size() != poses.size()) {
                continue;
            }
            const wire::Vec3 speed{(at.x() - seen_[i].x()) / kFrameSeconds, 0,
                                   (at.z() - seen_[i].z()) / kFrameSeconds};
            speeds.push_back(speed);
            if (speeds_.size() != poses.size()) {
                continue;
            }
            const auto change = std::hypot(speed.x() - speeds_[i].x(), speed.z() - speeds_[i].z());
            EXPECT_LT(change, kMaxChangeOfSpeed) << "person " << i << " at " << seconds;
            // Whoever turns back on the spot has no speed for a moment.
            stood_[i] = length(speed) < 0.1F * kMetresPerSecond ? stood_[i] + 1 : 0;
            EXPECT_LT(stood_[i], 4) << "person " << i << " at " << seconds;
        }
        seen_ = seen;
        speeds_ = speeds;
    }

    std::mt19937 random_{4};
    std::vector<wire::WorldPosition> places_{3, kOrigin};
    std::vector<float> headings_{0.0F, 1.0F, 2.0F};
    std::vector<wire::Vec3> seen_;
    std::vector<wire::Vec3> speeds_;
    std::vector<int> stood_ = std::vector<int>(3);
};

/// Everything waits until the pause is over, then comes at once.
Network pauses_of(double seconds) {
    return [seconds](std::uint32_t tick, double) {
        const auto since = std::fmod(static_cast<double>(tick) / kTicksPerSecond, 5.0) - 2.0;
        return std::optional{since >= 0.0 && since < seconds ? seconds - since : 0.0};
    };
}

TEST_F(EvenMotionTest, OverACleanConnection) {
    show([](std::uint32_t, double) { return std::optional{0.0}; });
}

TEST_F(EvenMotionTest, WithNewsThatComesUnevenly) {
    show([](std::uint32_t, double chance) { return std::optional{0.030 * chance}; });
}

TEST_F(EvenMotionTest, WhenSomeNewsIsLost) {
    show([](std::uint32_t, double chance) {
        return chance < 0.05 ? std::nullopt : std::optional{0.020 * chance};
    });
}

TEST_F(EvenMotionTest, WhenSomeNewsIsOvertaken) {
    show([](std::uint32_t, double chance) { return std::optional{chance < 0.1 ? 0.045 : 0.0}; });
}

TEST_F(EvenMotionTest, AcrossPausesOf150Milliseconds) { show(pauses_of(0.15)); }

TEST_F(EvenMotionTest, AcrossPausesOf300Milliseconds) { show(pauses_of(0.30)); }

}  // namespace
}  // namespace vw::client
