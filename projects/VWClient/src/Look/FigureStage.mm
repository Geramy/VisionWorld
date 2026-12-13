#include <VWClient/Look/FigureStage.hpp>

#include <VWClient/Graphics/GraphicsSettings.hpp>
#include <VWClientCore/Look/ShownFigure.hpp>

#include <algorithm>
#include <numbers>
#include <span>
#include <utility>

namespace vw::client {
namespace {

constexpr float kNearMetres = 0.1F;

simd_float4x4 clip_from_eye(const FigureCamera::View& view) {
    return {{{view.distance / view.half_width, 0, 0, 0},
             {0, view.distance / view.half_height, 0, 0},
             {0, 0, 0, -1},
             {0, 0, kNearMetres, 0}}};
}

}  // namespace

FigureStage::FigureStage(id<MTLDevice> device, id<MTLLibrary> shaders, std::shared_ptr<DressingRoom> room)
    : room_(std::move(room)),
      queue_([device newCommandQueue]),
      pipelines_(device, shaders, ScreenPicture::kFormats),
      picture_(device),
      memory_(device),
      people_(pipelines_, device, AvatarPass::Behind::Window) {}

void FigureStage::draw(id<CAMetalDrawable> drawable, double shown_at, FigureCamera::Part part) {
    const auto before = std::exchange(shown_at_, shown_at);
    const auto seconds = before > 0.0 ? static_cast<float>(std::max(shown_at - before, 0.0)) : 0.0F;
    room_->introduce(people_.notes());
    const auto look = room_->look();
    const bool is_seen = look != nullptr && people_.notes() != nullptr && !people_.notes()->empty();
    const bool is_other = is_seen && look->person() != person_;
    if (is_other) {
        person_ = look->person();
    }
    if (std::exchange(part_, part) != part || is_other) {
        // While the face is changed it looks at the player and stands still.
        table_ = part == FigureCamera::Part::Face ? Turntable{0.0F} : Turntable{};
    }
    table_.turn(room_->take_turn());
    table_.advance(seconds);

    const auto ground = ground_.at(0.0F, 0.0F).height;
    camera_.advance(part, top_, seconds);
    const auto view = camera_.view(static_cast<float>(drawable.texture.width) /
                                   static_cast<float>(drawable.texture.height));
    const auto picture = picture_.into(drawable.texture, clip_from_eye(view), shown_at);
    const auto scene = uniforms(picture, view, ground);

    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    memory_.begin_frame(commands);
    if (is_seen) {
        const ShownFigure figure{.pose = {.player = ShownFigure::kId,
                                          .offset = {0.0F, ground, 0.0F},
                                          .yaw = std::numbers::pi_v<float>},
                                 .look = look,
                                 .turned = table_.angle()};
        const ViewBounds bounds{{scene.views, 1}};
        people_.prepare(commands, {}, ground_,
                        {.eye = scene.views[0].eye_position,
                         .bounds = bounds,
                         .scene = scene,
                         .memory = memory_,
                         .shown_at = shown_at,
                         .own = &figure,
                         .graphics = GraphicsSettings::now()});
        if (!people_.placed().empty()) {
            top_ = people_.placed().front().top.y - ground;
        }
    }
    MTLRenderPassDescriptor* pass = picture.make_pass();
    // The window shows through.
    pass.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);
    // All around the figure is ground for its shadow.
    pass.stencilAttachment.clearStencil = 1;
    id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
    picture.set_views(encoder);
    memory_.write(std::span{&scene, 1}).bind(encoder, VWBufferIndexScene);
    if (is_seen) {
        people_.encode(encoder, false);
        people_.encode_shadows(encoder);
        people_.encode_soft(encoder, false);
    }
    [encoder endEncoding];
    [commands presentDrawable:drawable];
    [commands commit];
}

VWSceneUniforms FigureStage::uniforms(const EyePicture& picture, const FigureCamera::View& view,
                                      float ground) const {
    VWSceneUniforms scene{};
    // From ahead and above, as in front of a mirror, so that the shadow stays short and behind.
    scene.sun_direction = simd_normalize(simd_float3{0.14F, 0.75F, 0.5F});
    scene.sea_level = ground_.sea_level();
    auto world_from_eye = matrix_identity_float4x4;
    world_from_eye.columns[3] = {0.0F, ground + view.height, view.distance, 1.0F};
    auto& eye = scene.views[0];
    eye.projection_from_world = simd_mul(picture.eyes[0].clip_from_eye, simd_inverse(world_from_eye));
    eye.world_from_clip = simd_inverse(eye.projection_from_world);
    scene.middle_eye = eye.eye_position = world_from_eye.columns[3].xyz;
    return scene;
}

}  // namespace vw::client
