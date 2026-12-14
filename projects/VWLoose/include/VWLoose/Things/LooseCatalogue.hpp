#pragma once

#include <VWPhysics/Registry/Catalogue.hpp>

#include <cstdint>

namespace vw::loose {

/// Things that anybody can take, carry and throw. The numbers are sent and stored, so never
/// reuse one.
enum class LooseKind : std::uint16_t {
    Ball = 1,
    Crate = 2,
    Placed = 3,
};

/// What the physics knows of all of them, the same on the server and on every device.
class LooseCatalogue {
public:
    /// Somebody's body, which pushes things aside and is never pushed.
    static constexpr physics::KindId kPerson{1000};
    /// From the feet to the middle of that body, in metres.
    static constexpr float kPersonMiddle = 0.85F;

    [[nodiscard]] static physics::Catalogue make();
    [[nodiscard]] static bool has(LooseKind kind);
    [[nodiscard]] static constexpr physics::KindId number(LooseKind kind) {
        return physics::KindId{static_cast<std::uint16_t>(kind)};
    }
};

}  // namespace vw::loose
