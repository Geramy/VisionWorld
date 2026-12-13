#include "Visitor.hpp"

#include <VWBot/Weather/SkyCheck.hpp>
#include <VWServer/World/WorldServer.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

namespace vw::bot {
namespace {

using namespace std::chrono_literals;

/// What a person may notice of another who runs. Such limits hold while there is news:
/// nobody can tell what another does in a longer silence, so they may halt for as long as it
/// lasts and then appear where they really are.
constexpr float kLongSilenceSeconds = 0.2F;
struct Limits {
    /// In one drawn frame, beyond what running explains.
    float jump_metres;
    float halt_seconds;
};

/// A real server with one person on a perfect link and one on a bad one, in simulated time.
class Scene {
public:
    /// One step of the server in thirty takes as long as `slow_step`.
    explicit Scene(const LinkQuality& link, FrameRate rate = {},
                   std::chrono::milliseconds slow_step = kStep)
        : slow_step_(slow_step),
          near_(network_.attach(PeerId{1}), LinkQuality{}, 1, FrameRate{}, now_),
          far_(network_.attach(PeerId{2}), link, 1, rate, now_) {
        live(3s);
        EXPECT_TRUE(far_.visit().is_joined());
        forget();
    }

    void live(std::chrono::milliseconds time) {
        for (const auto ends_at = now_ + time; now_ < ends_at; now_ += 1ms) {
            if (now_ >= next_step_at_) {
                next_step_at_ = now_ + (++steps_ % 30 == 0 ? slow_step_ : kStep);
                world_.land().generator().finish();
                world_.step(now_);
                sky_metres_apart_ = std::max(sky_metres_apart_,
                                             SkyCheck::metres_apart(near_.sky(), far_.sky()));
            }
            near_.live();
            far_.live();
        }
    }

    void forget() {
        static_cast<void>(near_.seen());
        static_cast<void>(far_.seen());
        sky_metres_apart_ = 0.0;
    }

    /// How often the server put back the person on the bad link.
    [[nodiscard]] std::uint32_t corrections() { return far_.seen().corrections; }

    void expect_a_good_time(const Limits& limits) {
        for (auto* person : {&near_, &far_}) {
            const auto seen = person->seen();
            EXPECT_EQ(seen.corrections, 0U);
            const auto silence = seen.longest_silence_seconds;
            const auto excuse = silence > kLongSilenceSeconds ? silence : 0.0F;
            EXPECT_LT(seen.longest_jump_metres,
                      std::max(limits.jump_metres, excuse * Walker::kMetresPerSecond));
            EXPECT_LT(seen.longest_halt_seconds, std::max(limits.halt_seconds, excuse));
        }
        EXPECT_LT(sky_metres_apart_, SkyCheck::kMaxMetresApart);
    }

private:
    static constexpr std::chrono::milliseconds kStep{33};

    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(PeerId{1000});
    server::WorldServer<net::LoopbackTransport> world_{transport_, {}};
    TimePoint now_{1000s};
    TimePoint next_step_at_{};
    std::chrono::milliseconds slow_step_;
    int steps_ = 0;
    double sky_metres_apart_ = 0.0;
    Visitor near_;
    Visitor far_;
};

TEST(BadLinkWorldTest, NobodyNoticesAGoodLink) {
    Scene scene{LinkQuality::named("good")};
    scene.live(10s);
    scene.expect_a_good_time({0.1F, 0.05F});
}

TEST(BadLinkWorldTest, ABadLinkOnlyMakesOthersALittleUnsteady) {
    for (const auto* name : {"fair", "far", "lossy", "bursty"}) {
        SCOPED_TRACE(name);
        Scene scene{LinkQuality::named(name)};
        scene.live(10s);
        scene.expect_a_good_time({0.25F, 0.2F});
    }
}

TEST(BadLinkWorldTest, SlowAndUnevenFramesMakeNobodyJump) {
    for (const auto rate : {FrameRate{30, 0}, FrameRate{45, 0}, FrameRate{90, 10}}) {
        SCOPED_TRACE(rate.frames_per_second);
        Scene scene{LinkQuality::named("fair"), rate};
        scene.live(10s);
        scene.expect_a_good_time({0.25F, 0.2F});
    }
}

TEST(BadLinkWorldTest, AServerThatMissesItsStepsDoesNotUpsetAnybody) {
    for (const auto slow_step : {100ms, 300ms}) {
        SCOPED_TRACE(slow_step.count());
        Scene scene{LinkQuality::named("fair"), {}, slow_step};
        scene.live(10s);
        scene.expect_a_good_time({0.25F, 0.4F});
    }
}

TEST(BadLinkWorldTest, ABreakDoesNotThrowTheWalkerBack) {
    for (const auto delay : {20ms, 80ms, 200ms}) {
        SCOPED_TRACE(delay.count());
        auto link = LinkQuality::named("breaking");
        link.delay = delay;
        link.break_after = 5s;
        Scene scene{link};
        scene.live(5s);
        EXPECT_EQ(scene.corrections(), 0U);
        scene.forget();
        scene.live(5s);
        scene.expect_a_good_time({0.25F, 0.2F});
    }
}

}  // namespace
}  // namespace vw::bot
