#pragma once

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

#include <compare>
#include <cstdint>

namespace vw::land {

/// Where a city lies: a square of ground anywhere on the planet, turned as its founder liked.
/// It is flat in a frame of its own, which touches the sea under its middle.
struct CityPlace {
    static constexpr std::int32_t kSizeMetres = 1024;
    static constexpr double kHalfMetres = kSizeMetres / 2.0;

    /// A direction in the axes of the planet. Whole numbers, so that every computer has the
    /// same; the length does not count.
    struct Heading {
        static constexpr double kSteps = 1 << 30;

        [[nodiscard]] static Heading at(const globe::Vector& direction);
        [[nodiscard]] globe::Vector direction() const {
            return {static_cast<double>(x), static_cast<double>(y), static_cast<double>(z)};
        }
        [[nodiscard]] auto operator<=>(const Heading&) const = default;

        std::int32_t x = 0;
        std::int32_t y = 0;
        std::int32_t z = 0;
    };

    /// On the ground under or above `position`, with two of its sides to the north and south.
    [[nodiscard]] static CityPlace facing_north(const wire::WorldPosition& position);
    /// The same way round as `frame`.
    [[nodiscard]] static CityPlace in(const globe::LocalFrame& frame);

    /// Its axes: x along the rows of tiles, y up from the sea and z along the columns.
    [[nodiscard]] globe::LocalFrame frame() const {
        return globe::LocalFrame::facing(middle, ahead.direction());
    }
    /// False for numbers that are no square on the ground.
    [[nodiscard]] bool is_valid() const;

    [[nodiscard]] std::uint64_t packed() const {
        const auto mixed = static_cast<std::uint64_t>(middle.x) * 0x9E37'79B9'7F4A'7C15U ^
                           static_cast<std::uint64_t>(middle.y) * 0xC2B2'AE3D'27D4'EB4FU;
        return mixed ^ static_cast<std::uint64_t>(middle.z);
    }
    [[nodiscard]] auto operator<=>(const CityPlace&) const = default;

    /// At the level of the sea.
    globe::Place middle{};
    /// Where its -z points.
    Heading ahead{};
};

}  // namespace vw::land
