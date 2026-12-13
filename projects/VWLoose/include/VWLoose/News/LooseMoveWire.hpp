#pragma once

#include <VWPhysics/Bodies/BodyView.hpp>
#include <VWSchemas/objects/LooseMoves_generated.h>

#include <optional>

namespace vw::loose {

/// A moving thing in 30 bytes: near `origin` right to a millimetre, further away to 4 mm, and
/// faster than 128 m/s no more than that.
struct LooseMoveWire {
    static constexpr double kNearMetres = 31.0;
    static constexpr double kFarMetres = 127.0;

    /// Empty for what is too far from `origin`.
    static std::optional<wire::LooseMove> write(const physics::BodyView& view,
                                                const globe::Place& origin, bool is_held);
    /// Empty for what is no thing.
    static std::optional<physics::BodyView> read(const wire::LooseMove& move,
                                                 const globe::Place& origin);
    [[nodiscard]] static bool is_held(const wire::LooseMove& move) {
        return (move.flags() & kHeld) != 0;
    }

private:
    static constexpr unsigned kFar = 4;
    static constexpr unsigned kHeld = 8;
};

}  // namespace vw::loose
