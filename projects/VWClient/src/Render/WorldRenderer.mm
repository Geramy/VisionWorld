#include <VWClient/Render/WorldRenderer.hpp>

#include <VWClient/App/WatchedSetting.hpp>
#include <VWClient/Hud/FlatSpaces.hpp>
#include <VWClient/Render/LayerReader.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <optional>

namespace vw::client {
namespace {

/// Far is infinite. Nothing nearer than 10 cm is drawn.
constexpr simd_float2 kDepthRange{INFINITY, 0.1F};

NSString* const kGazeOnButtons = @"GazeOnButtons";

}  // namespace

WorldRenderer::WorldRenderer(cp_layer_renderer_t layer, id<MTLDevice> device, SignNews& sign,
                             OptionsLink& options)
    : queue_([device newCommandQueue]),
      pipelines_(device, [device newDefaultLibrary], LayerReader::formats_of(layer)),
      world_(pipelines_, device, sign, options),
      ground_(device),
      gaze_areas_(pipelines_),
      capture_(device) {
    [NSUserDefaults.standardUserDefaults registerDefaults:@{kGazeOnButtons : @YES}];
}

void WorldRenderer::draw(cp_drawable_t drawable, HeadTracker& head, OwnBody& body,
                         WorldMoment moment, FrameWatchers& watchers) {
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    world_.begin_frame(commands);

    cp_drawable_set_depth_range(drawable, kDepthRange);
    const auto room_from_head = head.place(drawable);
    auto picture = LayerReader::picture_of(drawable);
    watchers.passes.begin_frame();
    picture.stamps = watchers.passes.stamps(PassTimes::Pass::World);
    picture.ground = ground_.fitting(picture.depth);
    hud_fit_.apply(world_.hud(), drawable);
    watchers.stages.end(FrameStage::Head);
    if (moment.shows_world() && moment.sees_own_body) {
        moment.own_body = body.figure(room_from_head, picture.shown_at, moment.room);
    }
    watchers.stages.end(FrameStage::OwnBody);
    world_.draw(commands, picture, room_from_head, moment);
    draw_gaze_areas(commands, drawable, picture, watchers.passes, room_from_head, moment.options);
    capture_.encode(commands, drawable);

    watchers.stages.end(FrameStage::Drawing);
    cp_drawable_encode_present(drawable, commands);
    watchers.watch(commands, drawable, !moment.shows_world());
    [commands commit];
}

void WorldRenderer::draw_gaze_areas(id<MTLCommandBuffer> commands, cp_drawable_t drawable,
                                    EyePicture picture, PassTimes& times,
                                    const simd_float4x4& room_from_head,
                                    const std::optional<OptionsMoment>& options) {
    if (!gaze_areas_.is_supported()) {
        return;
    }
    gaze_areas_.begin_frame(drawable);
    world_.options().for_each_row(options, [&](std::uint64_t name, const VWGazeArea& row) {
        gaze_areas_.add(name, row);
    });
    add_row_of_buttons();
    if (gaze_areas_.empty()) {
        return;
    }
    picture.stamps = times.stamps(PassTimes::Pass::GazeAreas);
    id<MTLRenderCommandEncoder> encoder = [commands
        renderCommandEncoderWithDescriptor:gaze_areas_.make_pass(picture.make_pass())];
    picture.set_views(encoder);
    FlatSpaces::bind(encoder, FlatSpaces::room(picture, room_from_head));
    gaze_areas_.encode(encoder);
    [encoder endEncoding];
}

void WorldRenderer::add_row_of_buttons() {
    if (!WatchedSetting::now<[]() -> bool { return [NSUserDefaults.standardUserDefaults boolForKey:kGazeOnButtons]; }>()) {
        return;
    }
    const auto add = [&](const std::optional<RoundTarget>& disc) {
        if (disc) {
            gaze_areas_.add(disc->area, *disc);
        }
    };
    add(world_.small_map());
    std::ranges::for_each(world_.side_buttons(), add);
}

}  // namespace vw::client
