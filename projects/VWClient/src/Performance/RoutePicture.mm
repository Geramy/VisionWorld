#include <VWClient/Performance/RoutePicture.hpp>

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Terrain/PreviewTerrain.hpp>

#import <ImageIO/ImageIO.h>

#include <array>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr MTLPixelFormat kColor = MTLPixelFormatBGRA8Unorm_sRGB;
constexpr MTLPixelFormat kDepth = MTLPixelFormatDepth32Float;
constexpr NSUInteger kEyes = 2;
constexpr float kEyeHeight = VW_FIGURE_EYE_HEIGHT;
constexpr float kWalkingSpeed = 1.4F;
constexpr float kFullyDarkened = 1.0F;

id<MTLTexture> make_texture(id<MTLDevice> device, MTLPixelFormat format, RoutePicture::Size size) {
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                                                           width:size.width
                                                          height:size.height
                                                       mipmapped:NO];
    descriptor.textureType = MTLTextureType2DArray;
    descriptor.arrayLength = kEyes;
    descriptor.usage = MTLTextureUsageRenderTarget;
    descriptor.storageMode = MTLStorageModePrivate;
    return [device newTextureWithDescriptor:descriptor];
}

simd_float4x4 turned(const RouteStop& stop) {
    constexpr auto kRadians = std::numbers::pi_v<float> / 180.0F;
    return simd_matrix4x4(simd_mul(simd_quaternion(stop.yaw * kRadians, simd_float3{0, 1, 0}),
                                   simd_quaternion(stop.pitch * kRadians, simd_float3{1, 0, 0})));
}

/// 100 degrees wide, which is about what an eye sees in the headset.
simd_float4x4 projection(RoutePicture::Size size) {
    constexpr float kNear = 0.1F;
    const auto across = 1.0F / std::tan(50.0F * std::numbers::pi_v<float> / 180.0F);
    const auto shape = static_cast<float>(size.width) / static_cast<float>(size.height);
    return {{{across, 0, 0, 0}, {0, across * shape, 0, 0}, {0, 0, 0, -1}, {0, 0, kNear, 0}}};
}

}  // namespace

RoutePicture::RoutePicture(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, Size size)
    : size_(size),
      pipelines_(device, library, {.color = kColor, .depth = kDepth, .view_count = kEyes}),
      ground_textures_(device, resources),
      even_ground_(GroundTextures::even(device)),
      clouds_(device, library),
      ground_noise_(device, library),
      terrain_(pipelines_, device, PreviewTerrain{}),
      avatars_(pipelines_, device),
      sky_(pipelines_),
      water_(pipelines_),
      edge_shade_(pipelines_),
      color_(make_texture(device, kColor, size)),
      depth_(make_texture(device, kDepth, size)) {}

void RoutePicture::encode(id<MTLCommandBuffer> commands, const RouteStop& stop, FrameParts parts) {
    const auto uniforms = make_uniforms(stop, parts);
    const auto people = people_at(stop);
    clouds_.update(commands, uniforms.clouds);
    if (parts.has(FramePart::People)) {
        // Nobody moves, so pictures still being drawn may share the memory.
        avatars_.prepare(commands, people, WorldGround{},
                         {.eye = uniforms.views[0].eye_position,
                          .bounds = ViewBounds{{uniforms.views, kEyes}},
                          .scene = uniforms,
                          .slot = 0,
                          .shown_at = 0.0});
    }
    id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:make_pass()];
    const MTLViewport whole{0, 0, static_cast<double>(size_.width), static_cast<double>(size_.height), 0, 1};
    const std::array viewports{whole, whole};
    const std::array<MTLVertexAmplificationViewMapping, kEyes> mappings{{{0, 0}, {1, 1}}};
    [encoder setViewports:viewports.data() count:kEyes];
    [encoder setVertexAmplificationCount:kEyes viewMappings:mappings.data()];
    [encoder setVertexBytes:&uniforms length:sizeof(uniforms) atIndex:VWBufferIndexScene];
    [encoder setFragmentBytes:&uniforms length:sizeof(uniforms) atIndex:VWBufferIndexScene];
    (parts.has(FramePart::GroundPictures) ? ground_textures_ : even_ground_).bind(encoder);
    clouds_.bind(encoder);
    ground_noise_.bind(encoder);

    if (parts.has(FramePart::Land)) {
        terrain_.encode(encoder);
    }
    if (parts.has(FramePart::People)) {
        avatars_.encode(encoder);
    }
    if (parts.has(FramePart::Sky)) {
        sky_.encode(encoder);
    }
    if (parts.has(FramePart::Water)) {
        water_.encode(encoder);
    }
    if (parts.has(FramePart::DarkEdges) && stop.is_walking) {
        edge_shade_.encode(encoder, -turned(stop).columns[2].xyz, kFullyDarkened);
    }
    [encoder endEncoding];
}

MTLRenderPassDescriptor* RoutePicture::make_pass() const {
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture = color_;
    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.depthAttachment.texture = depth_;
    pass.depthAttachment.loadAction = MTLLoadActionClear;
    pass.depthAttachment.storeAction = MTLStoreActionStore;
    pass.depthAttachment.clearDepth = 0;
    pass.renderTargetArrayLength = kEyes;
    return pass;
}

VWSceneUniforms RoutePicture::make_uniforms(const RouteStop& stop, FrameParts parts) const {
    constexpr float kHalfEyeGap = 0.032F;
    VWSceneUniforms uniforms{};
    uniforms.sun_direction = simd_normalize(simd_float3{0.45F, 0.55F, -0.35F});
    uniforms.sea_level = PreviewTerrain::kSeaLevel;
    uniforms.time_seconds = 3.0F;
    uniforms.ground_offset = {512.0F, 512.0F};
    uniforms.clouds = {.pattern = {{12000.0F, 31000.0F}, {2000.0F, 5000.0F}},
                       .change = 11.3F,
                       .cover = parts.has(FramePart::Clouds) ? 0.45F : 0.0F,
                       .seed = 7};

    auto world_from_head = turned(stop);
    const auto ground = PreviewTerrain::surface_at(stop.x, stop.z).position.y;
    world_from_head.columns[3] = {stop.x, ground + kEyeHeight, stop.z, 1};
    for (NSUInteger i = 0; i < kEyes; ++i) {
        auto world_from_eye = world_from_head;
        world_from_eye.columns[3] += world_from_head.columns[0] * (i == 0 ? -kHalfEyeGap : kHalfEyeGap);
        auto& view = uniforms.views[i];
        view.projection_from_world = simd_mul(projection(size_), simd_inverse(world_from_eye));
        view.world_from_clip = simd_inverse(view.projection_from_world);
        view.eye_position = world_from_eye.columns[3].xyz;
    }
    return uniforms;
}

/// In rows before the player, the nearest 2.5 m away, as in a lively place.
std::vector<AvatarPose> RoutePicture::people_at(const RouteStop& stop) {
    constexpr float kGap = 1.6F;
    constexpr std::size_t kPerRow = 10;
    const auto turn = turned(stop);
    const auto ahead = simd_normalize(simd_float3{-turn.columns[2].x, 0, -turn.columns[2].z});
    const auto right = simd_normalize(simd_float3{turn.columns[0].x, 0, turn.columns[0].z});
    std::vector<AvatarPose> people;
    for (std::size_t i = 0; i < stop.people; ++i) {
        const auto row = static_cast<float>(i / kPerRow);
        const auto place = static_cast<float>(i % kPerRow) - 4.5F + 0.4F * std::sin(row * 5.0F);
        const auto at = simd_float3{stop.x, 0, stop.z} + ahead * (2.5F + row * kGap) + right * (place * kGap);
        people.push_back({.player = PlayerId{i + 1},
                          .offset = {at.x, 0, at.z},
                          .yaw = static_cast<float>(i),
                          .metres_per_second = i % 3 == 0 ? kWalkingSpeed : 0.0F,
                          .stride = static_cast<float>(i)});
    }
    return people;
}

std::vector<std::uint8_t> RoutePicture::read(id<MTLCommandQueue> queue) const {
    const auto row_bytes = size_.width * 4;
    id<MTLBuffer> pixels = [queue.device newBufferWithLength:row_bytes * size_.height
                                                     options:MTLResourceStorageModeShared];
    id<MTLCommandBuffer> commands = [queue commandBuffer];
    id<MTLBlitCommandEncoder> blit = [commands blitCommandEncoder];
    [blit copyFromTexture:color_
                     sourceSlice:0
                     sourceLevel:0
                    sourceOrigin:MTLOriginMake(0, 0, 0)
                      sourceSize:MTLSizeMake(size_.width, size_.height, 1)
                        toBuffer:pixels
               destinationOffset:0
          destinationBytesPerRow:row_bytes
        destinationBytesPerImage:row_bytes * size_.height];
    [blit endEncoding];
    [commands commit];
    [commands waitUntilCompleted];
    const auto* bytes = static_cast<const std::uint8_t*>(pixels.contents);
    return {bytes, bytes + pixels.length};
}

void RoutePicture::save(id<MTLCommandQueue> queue, NSURL* file) const {
    auto pixels = read(queue);
    const auto colors = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    constexpr auto kLayout = static_cast<std::uint32_t>(kCGImageAlphaNoneSkipFirst) |
                             static_cast<std::uint32_t>(kCGBitmapByteOrder32Little);
    const auto context = CGBitmapContextCreate(pixels.data(), size_.width, size_.height, 8, size_.width * 4,
                                               colors, kLayout);
    const auto image = CGBitmapContextCreateImage(context);
    const auto out = CGImageDestinationCreateWithURL((__bridge CFURLRef)file, CFSTR("public.png"), 1, nullptr);
    CGImageDestinationAddImage(out, image, nullptr);
    CGImageDestinationFinalize(out);
    CFRelease(out);
    CGImageRelease(image);
    CGContextRelease(context);
    CGColorSpaceRelease(colors);
}

}  // namespace vw::client
