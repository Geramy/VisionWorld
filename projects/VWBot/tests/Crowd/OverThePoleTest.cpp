#include <VWClientCore/World/AvatarMotion.hpp>
#include <VWClientCore/World/Whereabouts.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <list>
#include <optional>
#include <string>
#include <utility>

namespace vw::bot {
namespace {

constexpr PeerId kServer{1000};
constexpr auto kStep = std::chrono::milliseconds{33};
constexpr auto kSeconds = std::chrono::duration<float>(kStep).count();
constexpr float kMetresPerSecond = 50.0F;
constexpr float kMetresBefore = 900.0F;

/// Somebody with the classes of the app, who goes straight ahead as they see it. Their scene
/// moves along with them.
class Hiker {
public:
    using PlayerStance = client::PlayerStance;

    Hiker(net::LoopbackTransport transport, const wire::WorldPosition& from, float yaw)
        : transport_(std::move(transport)), from_(from), yaw_in_world_(yaw) {}
    Hiker(const Hiker&) = delete;
    Hiker& operator=(const Hiker&) = delete;

    void step(TimePoint now) {
        if (const auto news = visit_.receive([now] { return now; })) {
            if (!whereabouts_) {
                whereabouts_.emplace(news->start);
                yaw_ = whereabouts_->scene().yaw_from(from_, yaw_in_world_);
            }
            others_.add(*news, whereabouts_->scene());
        }
        others_.advance(kSeconds);
        if (!whereabouts_) {
            return;
        }
        if (visit_.others_in_view() > 0) {
            walk(now);
        }
        corrections_ += visit_.take_correction() ? 1 : 0;
    }

    [[nodiscard]] wire::WorldPosition place() const { return whereabouts_->scene().at({here_.x, 0, here_.z}); }
    [[nodiscard]] float walked() const { return walked_; }
    [[nodiscard]] int corrections() const { return corrections_; }
    [[nodiscard]] std::size_t in_view() const { return visit_.others_in_view(); }
    /// How far ahead and to the right the friend is seen. Empty when nobody is.
    [[nodiscard]] std::optional<PlayerStance> friend_seen() const {
        if (others_.poses().empty()) {
            return std::nullopt;
        }
        const auto& seen = others_.poses().front().offset;
        return PlayerStance{.x = seen.x() - here_.x, .z = seen.z() - here_.z};
    }

private:
    void walk(TimePoint now) {
        const auto metres = kMetresPerSecond * kSeconds;
        here_.x -= std::sin(yaw_) * metres;
        here_.z -= std::cos(yaw_) * metres;
        walked_ += metres;
        if (const auto move = whereabouts_->follow(here_)) {
            const auto there = (*move)(wire::Vec3{here_.x, 0, here_.z});
            here_.x = there.x();
            here_.z = there.z();
            others_.carry(*move);
        }
        visit_.stand({.place = place(), .yaw = whereabouts_->scene().yaw_at(place(), yaw_)}, kSeconds,
                     static_cast<std::uint32_t>(now.time_since_epoch() / std::chrono::milliseconds{1}));
    }

    net::LoopbackTransport transport_;
    wire::WorldPosition from_;
    float yaw_in_world_;
    std::uint32_t visits_ = 0;
    client::WorldVisit<net::LoopbackTransport> visit_{transport_, kServer, visits_, "Hiker"};
    std::optional<client::Whereabouts> whereabouts_;
    client::AvatarMotion others_;
    PlayerStance here_{};
    float yaw_ = 0.0F;
    float walked_ = 0.0F;
    int corrections_ = 0;
};

struct Crossing {
    const char* name;
    /// What they walk across.
    globe::Vector direction;
};

class OverThePoleTest : public testing::TestWithParam<Crossing> {};

TEST_P(OverThePoleTest, TwoGoStraightOnAndAreNeverSentBack) {
    const auto middle = position_of(globe::Place::above(GetParam().direction.normalized(), 0.0));
    const auto start = client::Scene{middle}.at({0.6F * kMetresBefore, 0, 0.8F * kMetresBefore});
    const auto way = offset_between(start, middle);
    const auto yaw = std::atan2(-way.x(), -way.z());

    net::LoopbackNetwork network;
    auto transport = network.attach(kServer);
    server::WorldRules rules;
    rules.spawn = start;
    server::WorldServer<net::LoopbackTransport> world{transport, rules};
    std::list<Hiker> hikers;
    hikers.emplace_back(network.attach(PeerId{1}), start, yaw);
    hikers.emplace_back(network.attach(PeerId{2}), start, yaw);

    double nearest = 1.0e9;
    std::optional<client::PlayerStance> first;
    for (TimePoint now{}; hikers.back().walked() < 2.0F * kMetresBefore; now += kStep) {
        ASSERT_LT(now, TimePoint{} + std::chrono::seconds{60});
        world.land().maker().finish();
        world.step(now);
        for (auto& hiker : hikers) {
            hiker.step(now);
        }
        if (hikers.back().walked() < 2.0F * kMetresPerSecond) {
            continue;
        }
        for (const auto& hiker : hikers) {
            ASSERT_EQ(hiker.in_view(), 1U) << hiker.walked();
            nearest = std::min<double>(nearest, metres_between(hiker.place(), middle));
        }
        const auto seen = hikers.front().friend_seen();
        ASSERT_TRUE(seen);
        first = first.value_or(*seen);
        // What the server tells is a moment old, always by about as much.
        ASSERT_NEAR(seen->x, first->x, 4.0F) << hikers.front().walked();
        ASSERT_NEAR(seen->z, first->z, 4.0F) << hikers.front().walked();
    }
    EXPECT_LT(nearest, 5.0);
    for (const auto& hiker : hikers) {
        EXPECT_EQ(hiker.corrections(), 0);
        EXPECT_NEAR(metres_between(hiker.place(), start), 2.0F * kMetresBefore, 15.0F) << "nobody walked in a bend";
    }
}

INSTANTIATE_TEST_SUITE_P(Places, OverThePoleTest,
                         testing::Values(Crossing{"NorthPole", {0, 1, 0}}, Crossing{"SouthPole", {0, -1, 0}},
                                         Crossing{"WhereThreePatchesMeet", {1, 1, 1}},
                                         Crossing{"WhereTwoPatchesMeet", {1, 0.2, 1}},
                                         Crossing{"OtherSideOfTheFirstMeridian", {0, 0.3, -1}}),
                         [](const auto& test) { return std::string{test.param.name}; });

}  // namespace
}  // namespace vw::bot
