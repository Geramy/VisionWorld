#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <span>

namespace vw::bot {

/// Keeps a bot from walking up to people until it fills their view.
class ElbowRoom {
public:
    static constexpr float kMetres = 1.2F;

    /// The step to take instead of `step`: around whoever is in the way, or none at all
    /// when there is no way around. `others` are where they stand, seen from the bot.
    [[nodiscard]] static wire::Vec3 around(const wire::Vec3& step, std::span<const wire::Vec3> others);
};

}  // namespace vw::bot
