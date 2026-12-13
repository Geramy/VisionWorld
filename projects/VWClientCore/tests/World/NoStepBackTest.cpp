#include "Cities.hpp"

#include <VWClientCore/Body/ActedBody.hpp>
#include <VWClientCore/Body/BodyPlace.hpp>
#include <VWClientCore/World/AvatarMotion.hpp>
#include <VWClientCore/World/OtherPlayers.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <optional>
#include <random>
#include <vector>

namespace vw::client {
namespace {

constexpr std::uint16_t kTicksPerSecond = 30;
constexpr std::uint32_t kTicks = 60 * kTicksPerSecond;
constexpr float kTickSeconds = 1.0F / kTicksPerSecond;
constexpr double kFrameSeconds = 1.0 / 90.0;
/// What is shown of somebody is no older than this.
constexpr std::uint32_t kShownTicks = 30;
constexpr float kMostMetresBack = 0.001F;
const wire::WorldPosition kOrigin = kCities.place(0, 0, {512, 0, 512});

struct Way {
    float heading = 0.0F;
    float speed = 0.0F;
};

/// How somebody walks, with a push of at most 3.5 m/s^2, as the bots do.
using Walk = std::function<Way(float seconds)>;
/// When the picture of a tick arrives. Empty when it is lost.
using Arrivals = std::function<std::optional<double>(std::uint32_t tick)>;
/// Ticks from one picture of them to the next.
using Rate = std::function<std::uint32_t(std::uint32_t tick)>;

Way straight(float) {
    return {0.5F, 1.4F};
}

Way turning(float seconds) {
    return {0.9F * seconds + std::sin(1.3F * seconds), 1.4F};
}

/// Walks for two seconds, brakes, stands and starts again.
Way stopping(float seconds) {
    const auto moment = std::fmod(seconds, 3.7F);
    const auto starts = 3.5F * moment;
    const auto brakes = 3.5F * (2.4F - moment);
    return {0.5F, std::clamp(std::min(starts, brakes), 0.0F, 1.4F)};
}

std::uint32_t always(std::uint32_t) {
    return 1;
}

std::uint32_t changing(std::uint32_t tick) {
    return 1U << (tick / 45 % 4);
}

class NoStepBackTest : public testing::Test {
protected:
    struct Datagram {
        double arrives = 0.0;
        std::uint32_t tick = 0;
        std::optional<wire::AvatarState> avatar;
        std::optional<HeldPose> pose;
    };
    struct Seen {
        int steps_back = 0;
        float furthest_back = 0.0F;
        double delay = 0.0;
    };

    /// The same on every computer, unlike the distributions of the standard library.
    double chance() { return static_cast<double>(random_()) / static_cast<double>(std::mt19937::max()); }

    /// As the headset had it: every 33 ms, 99 % within 50 ms, and every three seconds or so
    /// nothing for 100 to 166 ms, then all of it at once.
    Arrivals as_on_the_headset() {
        return [this, starts = 4.0, ends = 4.1](std::uint32_t tick) mutable -> std::optional<double> {
            const auto sent = static_cast<double>(tick) / kTicksPerSecond;
            if (sent > ends) {
                starts = ends + 1.0 + 4.0 * chance();
                ends = starts + 0.10 + 0.066 * chance();
            }
            const auto arrives = sent + 0.010 * chance();
            return sent > starts ? std::max(arrives, ends) : arrives;
        };
    }

    Arrivals with_losses() {
        return [this, usual = as_on_the_headset()](std::uint32_t tick) mutable -> std::optional<double> {
            const auto arrives = usual(tick);
            const auto luck = chance();
            return luck < 0.05 ? std::nullopt : std::optional{*arrives + (luck > 0.9 ? 0.050 : 0.0)};
        };
    }

    std::vector<Datagram> send(const Walk& walk, const Arrivals& arrivals, const Rate& rate) {
        std::vector<Datagram> sent;
        ActedBody body{7, ActedBody::Act::Talk};
        auto feet = kOrigin;
        ways_.clear();
        for (std::uint32_t tick = 1; tick <= kTicks; ++tick) {
            const auto way = walk(static_cast<float>(tick) * kTickSeconds);
            ways_.push_back(way);
            const wire::Vec3 speed{way.speed * std::cos(way.heading), 0, way.speed * std::sin(way.heading)};
            feet = moved_by(feet, {speed.x() * kTickSeconds, 0, speed.z() * kTickSeconds});
            body.advance(kTickSeconds, way.speed > 0.0F);
            const auto yaw = std::atan2(-speed.x(), -speed.z());
            const auto held = body.body(way.speed > 0.0F ? yaw : yaw_);
            yaw_ = held.yaw;
            const auto head = BodyPlace{.yaw = held.yaw}.to_world({held.eyes.x, 0.0F, held.eyes.z});
            Datagram datagram;
            datagram.tick = tick;
            if (tick % rate(tick) == 0) {
                datagram.avatar = {2, tick, moved_by(feet, {head.x, 0, head.z}), speed, held.yaw, 1};
            }
            if (tick % 3 == 0) {
                datagram.pose = HeldPose{PlayerId{2}, tick, tick, held};
            }
            if (const auto arrives = arrivals(tick)) {
                datagram.arrives = *arrives;
                sent.push_back(datagram);
                if (tick % 11 == 0) {
                    datagram.arrives += 0.03;
                    sent.push_back(datagram);
                }
            }
        }
        std::ranges::stable_sort(sent, {}, &Datagram::arrives);
        return sent;
    }

    Seen show(const Walk& walk, const Arrivals& arrivals, const Rate& rate = always) {
        const auto sent = send(walk, arrivals, rate);
        OtherPlayers others;
        AvatarMotion motion;
        Seen seen;
        std::optional<wire::Vec3> last;
        std::uint32_t newest = 0;
        auto next = sent.begin();
        for (double now = 0.0; now < kTicks * double{kTickSeconds}; now += kFrameSeconds) {
            for (; next != sent.end() && next->arrives <= now; ++next) {
                if (next->tick > newest) {
                    newest = next->tick;
                    others.advance_to(newest, kTicksPerSecond);
                }
                if (next->avatar) {
                    others.heard_of(std::span{&*next->avatar, 1}, PlayerId{1}, next->tick);
                }
                AvatarSnapshot snapshot{1, newest, kTicksPerSecond, kOrigin};
                for (const auto& [player, avatar] : others.in_view()) {
                    snapshot.avatars.push_back(avatar);
                }
                snapshot.sightings = others.recent();
                if (next->pose) {
                    snapshot.held.push_back(*next->pose);
                }
                motion.add(snapshot, Scene{kOrigin});
            }
            motion.advance(static_cast<float>(kFrameSeconds));
            if (motion.poses().empty()) {
                continue;
            }
            const auto place = motion.poses().front().offset;
            if (last && now > 2.0) {
                const auto back = metres_back({place.x() - last->x(), 0, place.z() - last->z()}, now);
                seen.steps_back += back > kMostMetresBack ? 1 : 0;
                seen.furthest_back = std::max(seen.furthest_back, back);
            }
            last = place;
        }
        return seen;
    }

    /// How far a step goes against every way that they took lately.
    [[nodiscard]] float metres_back(const wire::Vec3& step, double now) const {
        const auto newest = static_cast<std::uint32_t>(now * kTicksPerSecond);
        auto back = std::numeric_limits<float>::infinity();
        for (auto tick = newest > kShownTicks ? newest - kShownTicks : 1; tick <= newest; ++tick) {
            const auto heading = ways_[std::min<std::size_t>(tick, ways_.size()) - 1].heading;
            back = std::min(back, -(step.x() * std::cos(heading) + step.z() * std::sin(heading)));
        }
        return back;
    }

    void expect_no_step_back(const Arrivals& arrivals, const Rate& rate = always) {
        for (const auto& [name, walk] : {std::pair{"straight", Walk{straight}}, std::pair{"turning", Walk{turning}},
                                         std::pair{"stopping", Walk{stopping}}}) {
            const auto seen = show(walk, arrivals, rate);
            EXPECT_EQ(seen.steps_back, 0) << name << ", up to " << seen.furthest_back * 1000.0F << " mm";
        }
    }

    std::mt19937 random_{4};
    std::vector<Way> ways_;
    float yaw_ = 0.0F;
};

TEST_F(NoStepBackTest, WhenNewsComesEvenly) {
    expect_no_step_back([](std::uint32_t tick) { return std::optional{tick / double{kTicksPerSecond}}; });
}

TEST_F(NoStepBackTest, WhenNewsComesInBatches) {
    expect_no_step_back(as_on_the_headset());
}

TEST_F(NoStepBackTest, WhenNewsIsLostDoubledAndOvertaken) {
    expect_no_step_back(with_losses());
}

TEST_F(NoStepBackTest, WhenTheyAreToldOfMoreOrLessOften) {
    expect_no_step_back(as_on_the_headset(), changing);
    expect_no_step_back(with_losses(), changing);
}

}  // namespace
}  // namespace vw::client
