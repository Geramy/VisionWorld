#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/View/RoundTarget.hpp>

#import <CompositorServices/CompositorServices.h>

#include <cstdint>
#include <vector>

namespace vw::client {

/// Tells the headset which parts of the picture can be pinched. The headset lights up the one
/// that the player looks at, without telling the app, and a pinch names it. All are in one
/// flat space; see FlatSpaces.
class GazeAreas {
public:
    explicit GazeAreas(const PipelineFactory& factory);

    void begin_frame(cp_drawable_t drawable);

    /// `name` is never 0, and stays the same from frame to frame.
    void add(std::uint64_t name, VWGazeArea area);
    void add(std::uint64_t name, const RoundTarget& disc);
    [[nodiscard]] bool empty() const { return areas_.empty(); }

    /// `pass` is for the whole drawable; only its targets are replaced.
    [[nodiscard]] MTLRenderPassDescriptor* make_pass(MTLRenderPassDescriptor* pass) const;
    void encode(id<MTLRenderCommandEncoder> encoder) const;

    [[nodiscard]] bool is_supported() const { return pipeline_ != nil; }

private:
    id<MTLRenderPipelineState> pipeline_;
    cp_drawable_t drawable_ = nullptr;
    std::vector<VWGazeArea> areas_;
};

}  // namespace vw::client
