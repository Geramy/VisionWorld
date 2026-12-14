#include <VWServer/World/HeightRules.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Movement/JumpArc.hpp>

#include <algorithm>

namespace vw::server {
namespace {

float ceiling(float origin, TimePoint took_off, float scale, TimePoint now) {
    const auto in_air = std::chrono::duration<float>(now - took_off - HeightRules::kLateness).count();
    // Until the top of the arc they may be anywhere below the top.
    const auto since = std::max(in_air, JumpArc::seconds(scale) / 2.0F);
    return origin + JumpArc::height_at(since, scale) + HeightRules::kSlackMetres * scale;
}

}  // namespace

std::optional<Footing> HeightRules::after(const Footing& before, TimePoint moved_at, float height,
                                         float ground, float scale, TimePoint now,
                                         std::optional<ExtraJump> extra) {
    const auto slack = kSlackMetres * scale;
    if (height < ground - slack) {
        return std::nullopt;
    }
    // The usual slack allows disagreement over terrain height. It does not restore
    // the extra jump: the feet must come back to the floor and the marked arc end.
    constexpr float kContactMetres = 0.05F;
    const auto at_floor = height <= ground + kContactMetres * scale;
    if (before.extra_origin) {
        if (at_floor && height >= ground - kContactMetres * scale && !extra) {
            return Footing{ground};
        }
        const auto highest = ceiling(*before.extra_origin, *before.took_off_at, scale, now);
        return at_floor || height <= highest ? std::optional{before} : std::nullopt;
    }

    const auto left_at = before.took_off_at.value_or(moved_at);
    if (extra && !at_floor) {
        const auto took_off = now - extra->age;
        const auto first_at = took_off - extra->first_arc;
        const bool was_airborne = before.took_off_at ||
                                  extra->previous_height > before.ground_metres + kContactMetres * scale;
        // If the early packets were lost, the last observed floor anchors a fresh first
        // jump. Otherwise the elapsed server time constrains the claimed first arc.
        const auto first_seconds = std::chrono::duration<float>(extra->first_arc).count();
        const auto observed_seconds =
            was_airborne ? std::chrono::duration<float>(took_off - left_at - kLateness).count() : 0.0F;
        const auto origin = before.ground_metres +
                            JumpArc::height_at(std::max(first_seconds, observed_seconds), scale);
        const auto time_slack = kLateness + std::chrono::duration<float>(JumpArc::seconds(scale) / 2.0F);
        const auto since_first = left_at - first_at;
        const auto plausible_start = was_airborne ? since_first <= time_slack && since_first >= -kLateness
                                                  : first_at >= moved_at - kLateness;
        if (plausible_start && origin >= ground - kContactMetres * scale &&
            height <= ceiling(origin, took_off, scale, now)) {
            return Footing{before.ground_metres, took_off, origin};
        }
    }
    if (height <= ground + slack) {
        return Footing{ground};
    }
    return height <= ceiling(before.ground_metres, left_at, scale, now)
               ? std::optional{Footing{before.ground_metres, left_at}}
               : std::nullopt;
}

std::optional<Footing> HeightRules::after(
    const PlayerSession& session, const wire::Move& move, std::optional<float> ground,
    TimePoint now, std::uint16_t first_arc, std::optional<std::uint16_t> extra_age) {
    if (!ground) {
        // Never grant or continue an extra arc without the authoritative floor.
        return extra_age || session.footing().extra_origin ? std::nullopt
                                                           : std::optional{session.footing()};
    }
    const auto& avatar = session.avatar();
    std::optional<ExtraJump> extra;
    if (extra_age) {
        extra = ExtraJump{height_of(avatar.position()), std::chrono::milliseconds{first_arc},
                          std::chrono::milliseconds{*extra_age}};
    }
    return after(session.footing(), session.last_moved_at(), height_of(move.position()), *ground,
                 avatar.scale(), now, extra);
}

}  // namespace vw::server
