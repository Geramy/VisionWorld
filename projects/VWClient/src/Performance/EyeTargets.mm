#include <VWClient/Performance/EyeTargets.hpp>

#include <VWClient/Render/GroundMask.hpp>

#import <ImageIO/ImageIO.h>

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

}  // namespace

EyeTargets::EyeTargets(id<MTLDevice> device, Size size)
    : size_(size), color_(make_texture(device, kColor, size)), depth_(make_texture(device, kDepth, size)),
      ground_(GroundMask{device}.fitting(color_)) {}

PipelineFactory::Formats EyeTargets::formats() {
    return {.color = kColor, .depth = kDepth, .view_count = kEyes};
}

id<MTLRenderCommandEncoder> EyeTargets::begin(id<MTLCommandBuffer> commands, const VWSceneUniforms& uniforms) const {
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

    id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
    const MTLViewport whole{0, 0, static_cast<double>(size_.width), static_cast<double>(size_.height), 0, 1};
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
