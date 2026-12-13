#pragma once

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
    };

    EyeTargets(id<MTLDevice> device, Size size);

    /// What pipelines that draw here have to fit.
    [[nodiscard]] static PipelineFactory::Formats formats();

    /// Both eyes at once, with `uniforms` in place. The caller ends the encoding.
    [[nodiscard]] id<MTLRenderCommandEncoder> begin(id<MTLCommandBuffer> commands,
                                                    const VWSceneUniforms& uniforms) const;

    /// What the left eye saw last: blue, green, red and alpha of every pixel.
    [[nodiscard]] std::vector<std::uint8_t> read(id<MTLCommandQueue> queue) const;
    /// The same as an image file.
    void save(id<MTLCommandQueue> queue, NSURL* file) const;

private:
    Size size_;
    id<MTLTexture> color_;
    id<MTLTexture> depth_;
    id<MTLTexture> ground_;
};

}  // namespace vw::client
