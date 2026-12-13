#pragma once

#include <VWClient/Render/PictureLibrary.hpp>
#include <VWClient/Render/SkinMesh.hpp>
#include <VWClient/Render/SkinShaderTypes.h>
#include <VWClientCore/Look/SkinTemplate.hpp>
#include <VWScanCore/Pack/Pixels.hpp>

#import <Metal/Metal.h>

#include <span>
#include <vector>

namespace vw::client {

/// Paints one square picture of skin after another on the graphics chip, each from start() to
/// finish(). One thread only, and not the one that draws: finish() waits.
class SkinCanvas {
public:
    SkinCanvas(id<MTLDevice> device, id<MTLLibrary> shaders);

    /// Begins with nothing: all of it is see-through.
    void start(NSUInteger side);
    /// All of one picture of a person, in the colors of their look.
    void draw_usual(const PictureLibrary& pictures, const SkinMesh& mesh, const VWUsualSkin& skin);
    /// All of a picture that is as large, and whose colors do not yet count as much as they are solid.
    void draw_plain(id<MTLTexture> picture);
    /// Over what is there. The picture comes from finish().
    void draw(id<MTLTexture> picture, std::span<const SkinTemplate::Step> steps);
    /// Makes see-through again what is white in the picture.
    void take_away(id<MTLTexture> picture);
    /// With all halved sizes. Colors count as much as they are solid, so that empty places do not
    /// darken what is beside them. It stays the same when the next one starts.
    [[nodiscard]] id<MTLTexture> finish();
    /// All sizes of such a picture, the largest first, with plain colors again.
    [[nodiscard]] std::vector<scan::Pixels> read(id<MTLTexture> picture);

    [[nodiscard]] id<MTLDevice> device() const { return queue_.device; }

private:
    enum class Blend { None, Over, Away };
    [[nodiscard]] id<MTLRenderPipelineState> make(id<MTLLibrary> shaders, NSString* vertex, NSString* fragment,
                                                  Blend blend) const;

    id<MTLCommandQueue> queue_;
    id<MTLRenderPipelineState> usual_;
    id<MTLRenderPipelineState> marked_;
    id<MTLRenderPipelineState> plain_;
    id<MTLRenderPipelineState> drawn_;
    id<MTLRenderPipelineState> taken_away_;
    id<MTLTexture> picture_;
    id<MTLCommandBuffer> commands_;
    id<MTLRenderCommandEncoder> encoder_;
};

}  // namespace vw::client
