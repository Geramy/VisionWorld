#include <VWClient/Map/MapPass.hpp>

#include <VWClient/Map/MapSettings.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Hud/RestLook.hpp>
#include <VWClientCore/Map/MapLook.hpp>
#include <VWClientCore/Movement/Heading.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

constexpr auto kName = "map";
/// A pinch that began on it names it so; see GazeAreas.
constexpr std::uint64_t kArea = 1;

/// Only the player, large enough for the button.
constexpr MapMark kOnButton{{0.0F, 0.0F}, 0.6F, MapMark::Kind::Self};

simd_float2 vector(const MapLens::Place& place) {
    return {place.x, place.z};
}

}  // namespace

MapPass::MapPass(const PipelineFactory& factory)
    : drawing_(factory, DepthUse::CoverAll),
      land_(factory.library()),
      folded_(MapSettings::is_folded() ? 1.0F : 0.0F) {
    disc_.self_up = {0, 1};
}

void MapPass::prepare(id<MTLCommandBuffer> commands, const MapMoment& moment,
                      const TerrainPass& built_in, PlayerHud& hud) {
    fold(hud.seconds());
    hang(hud, moment.world.large_map.is_open());
    const auto place = hud.place_of(kName);
    const auto was_shown = std::exchange(is_shown_, place.has_value());
    if (!place) {
        return;
    }
    disc_.centre = place->centre;
    // Whoever unfolds the map wants to see it.
    const auto look = RestLook::of(std::max(hud.awake(), 1.0F - folded_));
    disc_.right = place->right * (radius() * look.size);
    disc_.up = place->up * (radius() * look.size);
    disc_.opacity = look.opacity;

    const auto from_head = simd_mul(moment.world_from_room, moment.room_from_head);
    const auto up = from_head.columns[1];
    const auto forward = -from_head.columns[2];
    const MapLens::Place head{from_head.columns[3].x, from_head.columns[3].z};
    const MapLens lens{
        head, Heading::of({forward.x, forward.y, forward.z}, {up.x, up.y, up.z}),
        MapLook::kReachMetres * radius() / MapLook::kRadiusMetres};
    disc_.land = 1.0F - folded_;
    if (const auto move = scene_.follow(moment.world.scene)) {
        sheet_.carry(*move);
    }
    // Land that came while the map was hidden may have gone unseen.
    const bool had_land = std::exchange(has_land_, folded_ < 1.0F) && was_shown;
    const auto* land = moment.world.ground.server_land();
    const auto own_land = moment.world.large_map.own_land_version;
    const bool has_new_owner = std::exchange(seen_own_land_, own_land) != own_land;
    const bool is_new = std::exchange(seen_land_, land) != land || has_new_owner || !had_land;
    if (has_land_ && sheet_.update(head, MapLook::kReachMetres, is_new, hud.seconds())) {
        land_.draw(commands, moment, built_in, sheet_.middle());
    }
    if (has_land_) {
        lay_sheet(lens);
    }
    std::vector<MapLens::Place> own_waypoints;
    if (folded_ <= 0.5F) {
        constexpr auto kHalfCity = static_cast<float>(land::CityPlace::kSizeMetres) * 0.5F;
        std::set<land::CityPlace> seen;
        for (const auto& area : moment.world.large_map.own_land) {
            if (!seen.insert(area.place).second) continue;
            const auto p = moment.world.scene.from(things::CityFrame{area.place}.on_ground(kHalfCity, kHalfCity));
            own_waypoints.push_back({p.x(), p.z()});
        }
    }
    placed_ = folded_ > 0.5F ? std::span{&kOnButton, 1}
                             : marks_.place(lens, head, moment.world.others, moment.marked(),
                                            own_waypoints);
}

void MapPass::fold(float seconds) {
    const auto change = seconds / MapLook::kFoldSeconds;
    folded_ = std::clamp(folded_ + (MapSettings::is_folded() ? change : -change), 0.0F, 1.0F);
}

float MapPass::radius() const {
    return std::lerp(MapLook::kRadiusMetres, MapLook::kButtonMetres,
                     folded_ * folded_ * (3.0F - 2.0F * folded_));
}

void MapPass::hang(PlayerHud& hud, bool is_replaced) {
    // A bar has a button for it, so nothing is left of the folded one.
    const bool is_away = hud.layout().has_menu_bar() && folded_ >= 1.0F;
    const bool is_wanted = !is_replaced && !is_away && (hud.layout().has_menu_bar() || MapSettings::is_shown());
    const auto point = is_wanted ? std::optional{HudPoint::TopRight} : std::nullopt;
    const auto is_same = std::exchange(point_, point) == point;
    if (std::exchange(hung_radius_, radius()) == radius() && is_same) {
        return;
    }
    if (point) {
        const auto half = radius() + (1.0F - folded_) * MapLook::kMarkMetres;
        hud.put({.name = kName,
                 .point = *point,
                 .half_width_metres = half,
                 .half_height_metres = half,
                 .is_in_row = true,
                 .half_row_metres = MapLook::kButtonMetres,
                 .importance = 1});
    } else {
        hud.take_off(kName);
    }
}

std::optional<RoundTarget> MapPass::target(const PlayerHud& hud) const {
    auto place = hud.target_of(kName, radius());
    if (place) {
        place->area = kArea;
    }
    return place;
}

void MapPass::lay_sheet(const MapLens& lens) {
    const auto at = [&](const MapPoint& point) {
        return vector(sheet_.on_sheet(lens.to_world(point)));
    };
    disc_.sheet_centre = at({0, 0});
    disc_.sheet_right = at({1, 0}) - disc_.sheet_centre;
    disc_.sheet_up = at({0, 1}) - disc_.sheet_centre;
}

void MapPass::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (is_shown_) {
        drawing_.encode(encoder, disc_, land_.picture(), placed_);
    }
}

}  // namespace vw::client
