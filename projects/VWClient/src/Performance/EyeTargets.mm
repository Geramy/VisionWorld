#include <VWClient/Performance/EyeTargets.hpp>

#include <VWClient/Performance/HeadsetEyes.hpp>
#include <VWClient/Render/GroundMask.hpp>

#import <ImageIO/ImageIO.h>

#include <algorithm>
#include <array>

namespace vw::client {
namespace {

constexpr MTLPixelFormat kColor = MTLPixelFormatBGRA8Unorm_sRGB;
constexpr MTLPixelFormat kDepth = MTLPixelFormatDepth32Float;
constexpr NSUInteger kEyes = 2;

id<MTLTexture> make_texture(id<MTLDevice> device, MTLPixelFormat format, EyeTargets::Size size) {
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

EyeTargets::Size size_of(EyeTargets::Size wanted, id<MTLRasterizationRateMap> rates) {
    if (rates == nil) {
        return wanted;
    }
    const auto left = [rates physicalSizeForLayer:0];
    const auto right = [rates physicalSizeForLayer:1];
    return {std::max(left.width, right.width), std::max(left.height, right.height), true};
}

}  // namespace

EyeTargets::EyeTargets(id<MTLDevice> device, Size size)
    : rates_(size.is_as_headset ? HeadsetEyes::make_rates(device) : nil),
      size_(size_of(size, rates_)),
      color_(make_texture(device, kColor, size_)),
      depth_(make_texture(device, kDepth, size_)),
      ground_(GroundMask{device}.fitting(depth_)) {}

PipelineFactory::Formats EyeTargets::formats() {
    return {.color = kColor, .depth = kDepth, .view_count = kEyes};
}

float EyeTargets::points_high() const {
    return static_cast<float>(rates_ != nil ? rates_.screenSize.height : size_.height);
}

id<MTLRenderCommandEncoder> EyeTargets::begin(id<MTLCommandBuffer> commands, const VWSceneUniforms& uniforms,
                                                const PassStamps& stamps) const {
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture = color_;
    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.depthAttachment.texture = depth_;
    pass.depthAttachment.loadAction = MTLLoadActionClear;
    pass.depthAttachment.storeAction = MTLStoreActionStore;
    pass.depthAttachment.clearDepth = 0;
    pass.stencilAttachment.texture = ground_;
    pass.stencilAttachment.loadAction = MTLLoadActionClear;
    pass.stencilAttachment.storeAction = MTLStoreActionDontCare;
    pass.renderTargetArrayLength = kEyes;
    pass.rasterizationRateMap = rates_;
    stamps.attach(pass);

    id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
    const auto screen = rates_ != nil ? rates_.screenSize : MTLSizeMake(size_.width, size_.height, 0);
    const MTLViewport whole{0, 0, static_cast<double>(screen.width), static_cast<double>(screen.height), 0, 1};
    const std::array viewports{whole, whole};
    const std::array<MTLVertexAmplificationViewMapping, kEyes> mappings{{{0, 0}, {1, 1}}};
    [encoder setViewports:viewports.data() count:kEyes];
    [encoder setVertexAmplificationCount:kEyes viewMappings:mappings.data()];
    [encoder setVertexBytes:&uniforms length:sizeof(uniforms) atIndex:VWBufferIndexScene];
    [encoder setFragmentBytes:&uniforms length:sizeof(uniforms) atIndex:VWBufferIndexScene];
    return encoder;
}

std::vector<std::uint8_t> EyeTargets::read(id<MTLCommandQueue> queue) const {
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

void EyeTargets::save(id<MTLCommandQueue> queue, NSURL* file) const {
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
