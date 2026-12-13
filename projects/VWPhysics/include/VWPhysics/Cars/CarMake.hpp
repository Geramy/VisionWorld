#pragma once

#include <VWPhysics/Core/Real3.hpp>

#include <array>
#include <cstdint>

namespace vw::physics {

/// A wheel on a spring. Cars look along -z, with +x to the right and +y up.
struct Wheel {
    /// The middle of the wheel when its spring is pushed in as far as it goes.
    Real3 at;
    float radius = 0.32F;
    bool steers = false;
    bool drives = false;
};

/// What sort of car it is.
struct CarMake {
    static constexpr std::size_t kMostWheels = 6;

    std::array<Wheel, kMostWheels> wheels{};
    std::uint8_t wheel_count = 0;
    /// How far the springs let the wheels down, in metres.
    float travel = 0.25F;
    /// The share of that by which its own weight pushes them in.
    float pressed_at_rest = 0.4F;
    /// 1 comes to rest without swinging.
    float damping = 0.5F;
    /// Of good tyres on a dry road.
    float grip = 1.0F;
    /// Between the axles, in metres.
    float wheelbase = 2.6F;
    /// The sideways part of where the front wheels point, for each metre ahead.
    float sharpest_turn = 0.7F;
    float most_newtons = 6'000.0F;
    float watts = 90'000.0F;
    float braking_newtons = 14'000.0F;
    /// Newton at 1 m/s. Grows with the square of the speed.
    float air = 0.45F;

    /// A body of 1.7 by 0.7 by 4 metres and 1200 kg fits it.
    [[nodiscard]] static CarMake small_car();
};

/// What the person at the wheel wants. Their device turns the wheel smoothly.
struct CarWishes {
    /// From -1, full speed backwards, to 1.
    float ahead = 0.0F;
    /// From -1, left, to 1.
    float aside = 0.0F;
    /// From 0 to 1.
    float brake = 0.0F;
};

}  // namespace vw::physics
