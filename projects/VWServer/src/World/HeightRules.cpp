#include <VWServer/World/HeightRules.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Movement/JumpArc.hpp>

#include <algorithm>

namespace vw::server {

std::optional<Footing> HeightRules::after(const Footing& before, TimePoint moved_at, float height,
                                          float ground, float scale, TimePoint now) {
    const auto slack = kSlackMetres * scale;
    if (height < ground - slack) {
        return std::nullopt;
    }
    if (height <= ground + slack) {
        return Footing{ground, std::nullopt};
    }

    const auto left_at = before.left_ground_at.value_or(moved_at);
    const auto in_air = std::chrono::duration<float>(now - left_at - kLateness).count();
    // Until the top of the arc they may be anywhere below the top.
    const auto since = std::max(in_air, JumpArc::seconds(scale) / 2.0F);
    const auto highest = before.ground_metres + JumpArc::height_at(since, scale) + slack;
    return height <= highest ? std::optional{Footing{before.ground_metres, left_at}}
                             : std::nullopt;
}

bool HeightRules::allow(PlayerSession& session, const wire::Move& move,
                        std::optional<float> ground, TimePoint now) {
    if (!ground) {
        return true;
    }
    const auto footing = after(session.footing(), session.last_moved_at(),
                               height_of(move.position()), *ground, session.avatar().scale(), now);
    session.set_footing(footing.value_or(session.footing()));
    return footing.has_value();
}

}  // namespace vw::server
