#pragma once

#include <VWClient/Debug/PassTimes.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShaderTypes.h>

#import <Metal/Metal.h>

#include <cstdint>
#include <vector>

namespace vw::client {

/// Memory to draw both eyes into, as a headset's layer gives us, but without a headset.
class EyeTargets {
public:
    struct Size {
        NSUInteger width;
        NSUInteger height;
        /// Then it says itself how large it is; see HeadsetEyes.
        bool is_as_headset = false;
    };

    EyeTargets(id<MTLDevice> device, Size size);

    /// What pipelines that draw here have to fit.
    [[nodiscard]] static PipelineFactory::Formats formats();

    /// What the world takes for the height of the picture, as it counts for what is in the middle.
    [[nodiscard]] float points_high() const;
    /// How many are really drawn for both eyes.
    [[nodiscard]] std::size_t pixels() const { return 2 * size_.width * size_.height; }

    /// Both eyes at once, with `uniforms` in place. The caller ends the encoding.
    [[nodiscard]] id<MTLRenderCommandEncoder> begin(id<MTLCommandBuffer> commands,
                                                    const VWSceneUniforms& uniforms,
                                                    const PassStamps& stamps = {}) const;

    /// What the left eye saw last: blue, green, red and alpha of every pixel.
    [[nodiscard]] std::vector<std::uint8_t> read(id<MTLCommandQueue> queue) const;
    /// The same as an image file.
    void save(id<MTLCommandQueue> queue, NSURL* file) const;

private:
    id<MTLRasterizationRateMap> rates_;
    Size size_;
    id<MTLTexture> color_;
    id<MTLTexture> depth_;
    id<MTLTexture> ground_;
};

}  // namespace vw::client
