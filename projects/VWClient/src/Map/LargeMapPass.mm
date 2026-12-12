#include <VWClient/Map/LargeMapPass.hpp>

#include <VWClient/Map/MapPictures.hpp>
#include <VWClientCore/Movement/Heading.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <cmath>

namespace vw::client {
namespace {

/// The marks need not grow with the map.
constexpr MapMarks::Settings kMarks{
    .size = 0.45F,
    .closing_mark = MapMark{LargeMap::kClosingMark, LargeMap::kClosingSize, MapMark::Kind::Close}};

}  // namespace

LargeMapPass::LargeMapPass(const PipelineFactory& factory, id<MTLDevice> device)
    : device_(device), drawing_(factory, DepthUse::TestAndWrite), overview_(device), marks_(kMarks) {}

void LargeMapPass::prepare(id<MTLCommandBuffer> commands, const MapMoment& moment,
                           const TerrainPass& built_in, const MapSheetPass& near_land) {
    const auto& large = moment.world.large_map;
    if (large.new_tiles != nullptr) {
        overview_.load(*large.new_tiles);
        has_overview_ = !large.new_tiles->empty();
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
    const bool is_same = drawn_ && drawn_->reach == view.reach() &&
                         length(offset_between(drawn_->middle, view.middle())) == 0.0F &&
                         (has_overview_ || drawn_->near_land == near_land);
    drawn_ = Drawn{view.middle(), view.reach(), near_land};
    return !is_same;
}

void LargeMapPass::draw_land(id<MTLCommandBuffer> commands, const MapMoment& moment,
                             const TerrainPass& built_in, const MapSheetPass& near_land) {
    const auto& view = *moment.world.large_map.map.view();
    if (picture_ == nil) {
        picture_ = MapPictures::make_picture(device_, kPixels, false);
    }
    id<MTLRenderCommandEncoder> encoder = MapPictures::begin(commands, picture_);
    const auto middle = offset_between(moment.world.origin, view.middle());
    const VWMapSheet sheet{{middle.x(), middle.z()}, 2.0F * view.reach(),
                           moment.world.ground.sea_level(), moment.ground_offset};
    if (has_overview_) {
        overview_.encode(encoder, view, sheet);
    } else {
        near_land.encode_land(encoder, moment, built_in, sheet);
    }
    [encoder endEncoding];
}

void LargeMapPass::hang(const MapMoment& moment) {
    const auto& map = moment.world.large_map.map;
    const auto& view = *map.view();
    const auto in_world = [&](const wire::Vec3& v, float w) {
        return simd_mul(moment.world_from_room, simd_float4{v.x(), v.y(), v.z(), w}).xyz;
    };
    disc_.centre = in_world(map.target().centre, 1);
    disc_.right = in_world(map.target().right, 0);
    disc_.up = in_world(map.target().up, 0);
    disc_.sheet_centre = {0.5F, 0.5F};
    disc_.sheet_right = {0.5F, 0.0F};
    disc_.sheet_up = {0.0F, -0.5F};
    disc_.squares = view.reach() / kSectorSizeMetres;
    disc_.in_square =
        simd_float2{view.middle().local().x(), view.middle().local().z()} / kSectorSizeMetres;

    const auto from_head = simd_mul(moment.world_from_room, moment.room_from_head);
    const auto up = from_head.columns[1];
    const auto forward = -from_head.columns[2];
    const auto yaw = Heading::of({forward.x, forward.y, forward.z}, {up.x, up.y, up.z});
    disc_.self_up = {-std::sin(yaw), std::cos(yaw)};
    placed_ = marks_.place(view.lens(moment.world.origin),
                           {from_head.columns[3].x, from_head.columns[3].z}, moment.world.others,
                           moment.marked());
}

void LargeMapPass::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (picture_ != nil) {
        drawing_.encode(encoder, disc_, picture_, placed_);
    }
}

}  // namespace vw::client
