#pragma once

#import <Metal/Metal.h>

namespace vw::client {

/// A pipeline and the same with one even color for all it covers. Leaving something out shows
/// what lies behind it, which costs time too; painting it evenly tells what its look costs.
struct PaintablePipeline {
    [[nodiscard]] id<MTLRenderPipelineState> get(bool is_painted) const {
        return is_painted && painted != nil ? painted : usual;
    }

    id<MTLRenderPipelineState> usual;
    /// Nil outside of a measuring run.
    id<MTLRenderPipelineState> painted;
};

}  // namespace vw::client
