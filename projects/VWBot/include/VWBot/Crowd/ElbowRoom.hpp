#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <span>

namespace vw::bot {

/// Keeps a bot from walking up to people until it fills their view.
class ElbowRoom {
public:
    static constexpr float kMetres = 1.2F;

    /// Someone near, seen from the bot: where they are and how fast they walk.
    struct Other {
        wire::Vec3 place;
        wire::Vec3 velocity;
    };

    /// The velocity to take instead of `wanted`: past whoever will be in the way, or a
    /// slower one when there is no way past. It looks ahead, as `now`, the velocity the bot
    /// has, changes little by little, and it stays on the side it chose. Changes
    /// the order of `everyone`.
    [[nodiscard]] wire::Vec3 around(const wire::Vec3& wanted, const wire::Vec3& now,
                                    std::span<Other> everyone);

private:
    /// 1 while it passes people by turning from x towards z, -1 the other way, else 0.
    int side_ = 0;
};

}  // namespace vw::bot
