#pragma once

#include <VWLoose/Holding/Hold.hpp>
#include <VWPhysics/Bodies/BodyView.hpp>
#include <VWPhysics/Pulling/Pull.hpp>
#include <VWSchemas/objects/LooseHand_generated.h>
#include <VWSchemas/objects/LooseNews_generated.h>

#include <cstdint>
#include <optional>

namespace vw::loose {

/// Loose things and hands as packets carry them, to the last bit.
struct LooseWire {
    [[nodiscard]] static wire::LooseThing write(const physics::BodyView& view);
    /// Empty for a kind that is not known here.
    [[nodiscard]] static std::optional<physics::BodyView> read(const wire::LooseThing& thing);

    [[nodiscard]] static wire::LooseHand write(const Hold& hold, std::uint32_t count);
    /// How strong a hand is, only the world says.
    [[nodiscard]] static physics::Pull read(const wire::LooseHand& hand);
};

}  // namespace vw::loose
