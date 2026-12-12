#pragma once

#include <VWClient/Performance/RouteStop.hpp>
#include <VWClient/Render/AvatarPass.hpp>
#include <VWClient/Render/CloudPictures.hpp>
#include <VWClient/Render/EdgeShadePass.hpp>
#include <VWClient/Render/FrameParts.hpp>
#include <VWClient/Render/GroundNoise.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/SkyPass.hpp>
#include <VWClient/Render/TerrainPass.hpp>
#include <VWClient/Render/WaterPass.hpp>

#include <cstdint>
#include <vector>

namespace vw::client {

/// Draws a stop of the route for two eyes, as WorldRenderer does, but to memory. It needs
/// no headset. The map and messages are not in it.
class RoutePicture {
public:
    struct Size {
        NSUInteger width;
        NSUInteger height;
    };

    /// `resources` is the folder that holds the pictures of the ground.
    RoutePicture(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, Size size);

    void encode(id<MTLCommandBuffer> commands, const RouteStop& stop, FrameParts parts);

    /// What the left eye saw last: blue, green, red and alpha of every pixel.
    [[nodiscard]] std::vector<std::uint8_t> read(id<MTLCommandQueue> queue) const;
    /// The same as an image file.
    void save(id<MTLCommandQueue> queue, NSURL* file) const;

private:
    [[nodiscard]] MTLRenderPassDescriptor* make_pass() const;
    [[nodiscard]] VWSceneUniforms make_uniforms(const RouteStop& stop, FrameParts parts) const;
    [[nodiscard]] static std::vector<AvatarPose> people_at(const RouteStop& stop);

    Size size_;
    PipelineFactory pipelines_;
    GroundTextures ground_textures_;
    GroundTextures even_ground_;
    CloudPictures clouds_;
    GroundNoise ground_noise_;
    TerrainPass terrain_;
    AvatarPass avatars_;
    SkyPass sky_;
    WaterPass water_;
    EdgeShadePass edge_shade_;
    id<MTLTexture> color_;
    id<MTLTexture> depth_;
};

}  // namespace vw::client
