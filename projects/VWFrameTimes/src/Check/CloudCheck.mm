#include <VWFrameTimes/Check/CloudCheck.hpp>

#include <VWClient/Render/KeptCloudPictures.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <vector>

namespace vw::frame_times {
namespace {

using client::GraphicsStep;
using client::KeptCloudPictures;

constexpr NSUInteger kSide = 512;
constexpr float kSecondsEach = 1.0F / 90.0F;

VWSceneUniforms first_moment() {
    VWSceneUniforms scene{};
    scene.sun_direction = simd_normalize(simd_float3{0.45F, 0.55F, -0.35F});
    scene.middle_eye = {0.0F, 2.0F, 0.0F};
    scene.clouds = {.pattern = {{12000.0F, 31000.0F}, {2000.0F, 5000.0F}}, .change = 3.4F, .cover = 0.5F, .seed = 7};
    return scene;
}

/// Forwards, to where the view reaches furthest.
void move(VWSceneUniforms& scene, float metres) {
    constexpr float kWind = 12.0F * kSecondsEach;
    scene.middle_eye += simd_float3{metres / 2, 0.0F, -metres};
    scene.clouds.pattern[0] += simd_float2{kWind, -kWind / 2};
    scene.clouds.pattern[1] += simd_float2{2 * kWind, kWind};
    scene.clouds.change += kSecondsEach / 256.0F;
}

class SkyDrawing {
public:
    SkyDrawing(id<MTLDevice> device, id<MTLLibrary> library) : queue_([device newCommandQueue]) {
        MTLTextureDescriptor* picture = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB
                                                                                           width:kSide
                                                                                          height:kSide
                                                                                       mipmapped:NO];
        picture.usage = MTLTextureUsageRenderTarget;
        picture.storageMode = MTLStorageModeShared;
        picture_ = [device newTextureWithDescriptor:picture];
        MTLRenderPipelineDescriptor* sky = [MTLRenderPipelineDescriptor new];
        sky.vertexFunction = [library newFunctionWithName:@"sky_vertex"];
        sky.fragmentFunction = [library newFunctionWithName:@"sky_fragment"];
        sky.colorAttachments[0].pixelFormat = picture.pixelFormat;
        sky.inputPrimitiveTopology = MTLPrimitiveTopologyClassTriangle;
        pipeline_ = [device newRenderPipelineStateWithDescriptor:sky error:nil];
    }

    /// As one picture of the app. The colors of it are only read when somebody asks.
    std::vector<std::uint8_t> draw(KeptCloudPictures& clouds, VWSceneUniforms scene) {
        auto& view = scene.views[0];
        view.eye_position = scene.middle_eye;
        // Somebody who looks up at an angle, with the horizon at the lower edge.
        view.world_from_clip = {{{1.0F, 0.0F, 0.0F, 0.0F},
                                 {0.0F, 0.6F, 0.6F, 0.0F},
                                 {0.0F, 0.0F, 0.0F, 0.0F},
                                 {scene.middle_eye.x, scene.middle_eye.y + 0.6F, scene.middle_eye.z - 0.8F, 1.0F}}};
        id<MTLCommandBuffer> commands = [queue_ commandBuffer];
        clouds.update(commands, scene, GraphicsStep::Usual);
        MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture = picture_;
        pass.colorAttachments[0].loadAction = MTLLoadActionDontCare;
        pass.colorAttachments[0].storeAction = MTLStoreActionStore;
        id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
        [encoder setRenderPipelineState:pipeline_];
        [encoder setFragmentBytes:&scene length:sizeof(scene) atIndex:VWBufferIndexScene];
        clouds.bind(encoder);
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [encoder endEncoding];
        [commands commit];
        [commands waitUntilCompleted];
        std::vector<std::uint8_t> colors(kSide * kSide * 4);
        [picture_ getBytes:colors.data() bytesPerRow:kSide * 4 fromRegion:MTLRegionMake2D(0, 0, kSide, kSide) mipmapLevel:0];
        return colors;
    }

private:
    id<MTLCommandQueue> queue_;
    id<MTLTexture> picture_;
    id<MTLRenderPipelineState> pipeline_;
};

int furthest_apart(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b) {
    int most = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        most = std::max(most, std::abs(int{a[i]} - int{b[i]}));
    }
    return most;
}

}  // namespace

bool CloudCheck::run() const {
    // Of 255. Nobody sees this in a sky that moves.
    constexpr int kMost = 3;
    SkyDrawing sky{device_, library_};
    KeptCloudPictures keeper{device_, library_};
    auto scene = first_moment();
    bool is_good = true;
    const auto check = [&](std::string_view when) {
        KeptCloudPictures fresh{device_, library_};
        const auto apart = furthest_apart(sky.draw(keeper, scene), sky.draw(fresh, scene));
        std::printf("%s: at most %d of 255 apart\n", when.data(), apart);
        is_good &= apart <= kMost;
    };
    const auto travel = [&](float metres_each) {
        for (int i = 0; i < 200; ++i) {
            move(scene, metres_each);
            (void)sky.draw(keeper, scene);
        }
    };
    check("at the start");
    travel(0.02F);
    check("walking");
    travel(0.8F);
    check("in a fast car");
    travel(4.8F);
    check("in a very fast plane");
    travel(40.0F);
    check("faster than any plane");
    scene.middle_eye.x -= 5000.0F;
    scene.clouds.pattern[0].x += 5000.0F;
    scene.clouds.pattern[1].x += 5000.0F;
    check("after the scene began somewhere else");
    scene.middle_eye.z -= 6000.0F;
    check("after a jump of 6 km");
    scene.clouds.cover = 0.8F;
    check("after the weather jumped");
    scene.clouds.cover = 0.0F;
    check("without clouds");
    travel(0.02F);
    scene.clouds.cover = 0.4F;
    check("when clouds come back");
    const auto clear = [&] {
        auto none = scene;
        none.clouds.cover = 0.0F;
        return sky.draw(keeper, none);
    }();
    const bool has_clouds = furthest_apart(clear, sky.draw(keeper, scene)) > 50;
    std::printf("%s\n", has_clouds ? "There are clouds" : "There are NO clouds in this picture");
    return is_good && has_clouds;
}

}  // namespace vw::frame_times
