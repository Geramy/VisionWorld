#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Performance/EyeTargets.hpp>
#include <VWClient/Render/FrameMemory.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Render/ScenePasses.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::frame_times {

/// Draws land, sky and water as an app does, with nobody there.
class FarView {
public:
    struct Head {
        simd_float3 place;
        /// Degrees to the left of north, and up.
        float yaw;
        float pitch;
    };

    FarView(id<MTLDevice> device, id<MTLLibrary> library, NSURL* textures, client::EyeTargets::Size size);

    /// What the left eye sees.
    [[nodiscard]] std::vector<std::uint8_t> draw(const client::WorldGround& ground, const Head& head);
    /// How many corners of far land that takes, for both eyes together.
    [[nodiscard]] std::size_t corners(const client::WorldGround& ground, const Head& head);
    /// Pixels in a row of it.
    [[nodiscard]] std::size_t width() const { return targets_.width(); }
    /// As an image file, what was drawn last.
    void save(NSURL* file) const { targets_.save(queue_, file); }

private:
    [[nodiscard]] VWSceneUniforms uniforms(const Head& head) const;

    id<MTLCommandQueue> queue_;
    client::EyeTargets::Size size_;
    client::EyeTargets targets_;
    client::PipelineFactory pipelines_;
    client::GroundTextures textures_;
    client::FrameMemory memory_;
    client::ScenePasses scene_;
    /// For counting alone.
    client::FarLandPass far_land_;
};

}  // namespace vw::frame_times
