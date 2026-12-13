#include <VWClientCore/Timing/NearPhysics.hpp>
#include <VWPhysics/Backends/ProcessorBackEnd.hpp>
#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Walking/Mover.hpp>
#include <VWPhysics/World/PhysicsWorld.hpp>
#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <span>
#include <thread>
#include <vector>

namespace vw::client {
namespace {

using Clock = std::chrono::steady_clock;

constexpr physics::KindId kLoose{1};
constexpr physics::KindId kHeld{2};
constexpr physics::BodyId kHand{0};

class Gravity : public physics::IGravity<Gravity> {
public:
    static constexpr physics::PartId kId{1};

private:
    friend class physics::IGravity<Gravity>;
    [[nodiscard]] globe::Vector do_pull_at(const globe::Vector& from_centre) const {
        return globe::Ball::gravity_at(from_centre);
    }
};

class LevelLand : public physics::IGround<LevelLand> {
public:
    static constexpr physics::PartId kId{2};

private:
    friend class physics::IGround<LevelLand>;
    [[nodiscard]] bool do_heights(const physics::GroundWindow&, std::span<float> heights) const {
        std::ranges::fill(heights, 0.0F);
        return true;
    }
};

/// Metres east, up and south of the player, who is at the north pole.
[[nodiscard]] globe::Place at(double x, double y, double z) {
    return globe::Place::at({x, globe::Ball::kRadiusMetres + y, z});
}

[[nodiscard]] physics::Catalogue catalogue() {
    physics::Catalogue all;
    static_cast<void>(all.add(physics::MaterialId{1},
                              physics::Material{.friction = 0.6F, .density = 300.0F}));
    static_cast<void>(all.add(physics::ShapeId{1}, physics::Shape::box({0.2F, 0.2F, 0.2F})));
    physics::BodyKind kind;
    kind.shape = physics::ShapeId{1};
    kind.material = physics::MaterialId{1};
    static_cast<void>(all.add(kLoose, kind));
    kind.motion = physics::Motion::Led;
    static_cast<void>(all.add(kHeld, kind));
    return all;
}

class Stopwatch {
public:
    template <typename Work>
    void time(Work&& work) {
        const auto began = Clock::now();
        work();
        taken_.push_back(std::chrono::duration<double, std::milli>(Clock::now() - began).count());
    }

    [[nodiscard]] NearPhysics::Times times() {
        if (taken_.empty()) {
            return {};
        }
        std::ranges::sort(taken_);
        return {taken_[taken_.size() / 2], taken_[taken_.size() * 95 / 100], taken_.back()};
    }

private:
    std::vector<double> taken_;
};

}  // namespace

std::string NearPhysics::Result::line() const {
    std::array<char, 256> text{};
    std::snprintf(text.data(), text.size(),
                  "Physics near %u things, %.0f awake: step %.3f ms, 95 %% %.3f, worst %.3f; own "
                  "body %.4f, %.4f, %.4f; six steps again %.3f, %.3f, %.3f",
                  things, awake, step.median, step.slow, step.worst, body.median, body.slow,
                  body.worst, again.median, again.slow, again.worst);
    return text.data();
}

NearPhysics::Result NearPhysics::measure(std::uint32_t things, int steps, bool in_real_time) {
    const physics::Settings settings;
    physics::PhysicsWorld world{catalogue(), settings,
                                physics::Crew{physics::ProcessorBackEnd{1}}, Gravity{},
                                LevelLand{}};
    static_cast<void>(world.put({.card = {kHand, kHeld}, .place = at(0.5, 1.2, 0.0)}));
    // Stacks of three all around, out to 12 m.
    const auto stacks = (things + 2) / 3;
    for (std::uint32_t i = 0; i < things; ++i) {
        const auto stack = i / 3;
        const auto angle = 2.4 * stack;
        const auto away = 1.0 + 11.0 * std::sqrt((stack + 0.5) / stacks);
        static_cast<void>(world.put({.card = {physics::BodyId{i + 1}, kLoose},
                                     .place = at(away * std::cos(angle), 0.21 + 0.41 * (i % 3),
                                                 away * std::sin(angle))}));
    }

    constexpr int kAgain = 6;
    constexpr int kBetween = 30;
    Stopwatch step_watch;
    Stopwatch body_watch;
    Stopwatch again_watch;
    physics::WorldMemory before;
    physics::Mover own{world.state(), physics::PersonSize{}, {0.0, 1.0, 0.0}};
    auto feet = at(0.0, 0.0, 0.0);
    std::uint64_t awake = 0;
    volatile float kept = 0.0F;

    const auto lead_and_step = [&](int number) {
        const auto turned = 0.05 * number;
        world.lead(kHand, at(0.5 * std::cos(turned), 1.2, 0.5 * std::sin(turned)), {});
        const auto way = number / 15 % 2 == 0 ? 1.0F : -1.0F;
        for (std::uint32_t stack = 0; stack < stacks; stack += 2) {
            // Whoever is at the bottom keeps all three awake.
            world.push(physics::BodyId{3 * stack + 1}, {0.8F * way, 0.0F, 0.0F});
        }
        world.step();
    };

    auto next = Clock::now();
    for (int number = 0; number < steps; ++number) {
        step_watch.time([&] { lead_and_step(number); });
        awake += world.state().memory().awake.size();
        body_watch.time([&] {
            const auto angle = 0.01F * static_cast<float>(number);
            const physics::Real3 wanted{0.02F * std::cos(angle), 0.0F, 0.02F * std::sin(angle)};
            feet = physics::moved_on(feet, own.allowed(feet, wanted));
            kept = own.floor_at(feet, 0.0F).value_or(0.0F) + own.room_above(feet, 0.5F);
        });
        if (number % kBetween == kBetween - kAgain - 1) {
            world.save(before);
        } else if (number % kBetween == kBetween - 1) {
            again_watch.time([&] {
                world.go_back(before);
                for (int i = number - kAgain + 1; i <= number; ++i) {
                    lead_and_step(i);
                }
            });
        }
        if (in_real_time) {
            next += std::chrono::duration_cast<Clock::duration>(
                std::chrono::duration<float>(settings.step_seconds));
            std::this_thread::sleep_until(next);
        }
    }
    static_cast<void>(kept);
    return {things, static_cast<double>(awake) / std::max(steps, 1), step_watch.times(),
            body_watch.times(), again_watch.times()};
}

}  // namespace vw::client
