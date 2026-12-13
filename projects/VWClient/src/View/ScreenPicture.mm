#include <VWClient/View/ScreenPicture.hpp>

namespace vw::client {
namespace {

/// Nothing nearer is drawn. Far is infinite.
constexpr float kNearMetres = 0.1F;

simd_float4x4 projection_of(const ScreenEye& eye) {
    const auto unit = eye.points_per_unit();
    return {{{2.0F * unit / eye.screen().width, 0, 0, 0},
             {0, 2.0F * unit / eye.screen().height, 0, 0},
             {0, 0, 0, -1},
             {0, 0, kNearMetres, 0}}};
}

}  // namespace

EyePicture ScreenPicture::into(id<MTLTexture> color, const ScreenEye& eye, double shown_at) {
    return into(color, projection_of(eye), shown_at);
}

EyePicture ScreenPicture::into(id<MTLTexture> color, const simd_float4x4& clip_from_eye, double shown_at) {
    if (depth_.width != color.width || depth_.height != color.height) {
        MTLTextureDescriptor* descriptor =
            [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:kFormats.depth
                                                               width:color.width
                                                              height:color.height
                                                           mipmapped:NO];
        descriptor.usage = MTLTextureUsageRenderTarget;
        descriptor.storageMode = MTLStorageModeMemoryless;
        depth_ = [device_ newTextureWithDescriptor:descriptor];
        depth_.label = @"Screen depth";
    }
    EyePicture picture{.color = color,
                       .depth = depth_,
                       .ground = ground_.fitting(depth_),
                       .rates = nil,
                       .eyes = {},
                       .eye_count = 1,
                       .shown_at = shown_at};
    picture.eyes[0] = {.head_from_eye = matrix_identity_float4x4,
                       .clip_from_eye = clip_from_eye,
                       .viewport = {0, 0, static_cast<double>(color.width),
                                    static_cast<double>(color.height), 0, 1}};
    return picture;
}

simd_float4x4 ScreenPicture::room_from(const HeadPose& head) {
    const auto turn = simd_mul(simd_quaternion(head.yaw, simd_float3{0, 1, 0}),
                               simd_quaternion(head.pitch, simd_float3{1, 0, 0}));
    auto room_from_head = simd_matrix4x4(turn);
    room_from_head.columns[3] = {head.x, head.y, head.z, 1};
    return room_from_head;
}

}  // namespace vw::client
