#include <VWClient/Map/LargeMapPass.hpp>

#include <VWClient/Map/MapPictures.hpp>
#include <VWClientCore/Movement/Heading.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <set>
#include <vector>

namespace vw::client {
namespace {

/// The marks need not grow with the map.
constexpr MapMarks::Settings kMarks{
    .size = 0.45F,
    .closing_mark = MapMark{LargeMap::kClosingMark, LargeMap::kClosingSize, MapMark::Kind::Close},
    .zoom_in_mark = MapMark{LargeMap::kZoomInMark, LargeMap::kClosingSize, MapMark::Kind::ZoomIn},
    .zoom_out_mark = MapMark{LargeMap::kZoomOutMark, LargeMap::kClosingSize, MapMark::Kind::ZoomOut}};

std::vector<MapLens::Place> land_waypoints(const MapMoment& moment, const std::optional<CityMap>& cities,
                                           const MapLens::Place& self) {
    constexpr auto kHalfCity = static_cast<float>(land::CityPlace::kSizeMetres) * 0.5F;
    std::set<land::CityPlace> seen;
    std::vector<MapLens::Place> points;
    const auto add_city = [&](const land::CityPlace& city) {
        if (!seen.insert(city).second) return;
        const auto p = moment.world.scene.from(things::CityFrame{city}.on_ground(kHalfCity, kHalfCity));
        points.push_back({p.x(), p.z()});
    };
    for (const auto& area : moment.world.large_map.own_land) {
        add_city(area.place);
    }
    if (cities) {
        for (const auto& city : cities->cities) {
            add_city(city.place);
        }
    }
    std::ranges::sort(points, [&](const MapLens::Place& a, const MapLens::Place& b) {
        return std::hypot(a.x - self.x, a.z - self.z) < std::hypot(b.x - self.x, b.z - self.z);
    });
    return points;
}

}  // namespace

LargeMapPass::LargeMapPass(const PipelineFactory& factory, id<MTLDevice> device)
    : device_(device), drawing_(factory, DepthUse::TestAndWrite), overview_(factory.library()),
      city_drawing_(factory.library()), marks_(kMarks) {}

void LargeMapPass::prepare(id<MTLCommandBuffer> commands, const MapMoment& moment,
                           const TerrainPass& built_in, const MapSheetPass& near_land) {
    const auto& large = moment.world.large_map;
    if (large.new_tiles != nullptr) {
        overview_.learn(*large.new_tiles);
    }
    if (overview_.update(large.is_open(), std::chrono::steady_clock::now())) {
        drawn_.reset();
    }
    if (large.new_cities != nullptr) {
        cities_ = *large.new_cities;
        drawn_.reset();
    }
    if (!large.is_open()) {
        picture_ = nil;
        drawn_.reset();
        return;
    }
    if (has_changed(moment)) {
        draw_land(commands, moment, built_in, near_land);
    }
    hang(moment);
}

bool LargeMapPass::has_changed(const MapMoment& moment) {
    const auto& view = *moment.world.large_map.map.view();
    const auto* near_land = moment.world.ground.server_land();
    const auto own_land = moment.world.large_map.own_land_version;
    const bool is_same = drawn_ && drawn_->reach == view.reach() &&
                         length(offset_between(drawn_->middle, view.middle())) == 0.0F &&
                         (!overview_.is_empty() || drawn_->near_land == near_land) &&
                         drawn_->own_land == own_land;
    drawn_ = Drawn{view.middle(), view.reach(), near_land, own_land};
    return !is_same;
}

void LargeMapPass::draw_land(id<MTLCommandBuffer> commands, const MapMoment& moment,
                             const TerrainPass& built_in, const MapSheetPass& near_land) {
    const auto& view = *moment.world.large_map.map.view();
    if (picture_ == nil) {
        picture_ = MapPictures::make_picture(device_, kPixels, false);
    }
    id<MTLRenderCommandEncoder> encoder = MapPictures::begin(commands, picture_);
    const auto middle = moment.world.scene.from(view.middle());
    const VWMapSheet sheet{{middle.x(), middle.z()}, 2.0F * view.reach(),
                           moment.world.ground.sea_level(), moment.ground_offset};
    if (!overview_.is_empty()) {
        overview_.encode(encoder, view, sheet);
    } else {
        near_land.encode_land(encoder, moment, built_in, sheet);
    }
    if (cities_) {
        city_drawing_.encode(encoder, *cities_, sheet, view.middle(), static_cast<float>(kPixels));
    }
    near_land.encode_own_land(encoder, moment, sheet, static_cast<float>(kPixels));
    [encoder endEncoding];
}

void LargeMapPass::hang(const MapMoment& moment) {
    const auto& map = moment.world.large_map.map;
    const auto& view = *map.view();
    const auto vector = [](const wire::Vec3& v) { return simd_float3{v.x(), v.y(), v.z()}; };
    disc_.centre = vector(map.target().centre);
    disc_.right = vector(map.target().right);
    disc_.up = vector(map.target().up);
    disc_.sheet_centre = {0.5F, 0.5F};
    disc_.sheet_right = {0.5F, 0.0F};
    disc_.sheet_up = {0.0F, -0.5F};
    disc_.land = 1.0F;

    const auto from_head = simd_mul(moment.world_from_room, moment.room_from_head);
    const auto up = from_head.columns[1];
    const auto forward = -from_head.columns[2];
    const auto yaw = Heading::of({forward.x, forward.y, forward.z}, {up.x, up.y, up.z});
    disc_.self_up = {-std::sin(yaw), std::cos(yaw)};
    const MapLens::Place self{from_head.columns[3].x, from_head.columns[3].z};
    const auto waypoints = land_waypoints(moment, cities_, self);
    placed_ = marks_.place(view.lens(moment.world.scene), self, moment.world.others,
                           moment.marked(), waypoints);
}

void LargeMapPass::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (picture_ != nil) {
        drawing_.encode(encoder, disc_, picture_, placed_);
    }
}

}  // namespace vw::client
