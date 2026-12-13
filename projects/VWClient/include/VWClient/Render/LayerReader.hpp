#pragma once

#include <VWClient/Render/EyePicture.hpp>
#include <VWClient/Render/PipelineFactory.hpp>

#import <CompositorServices/CompositorServices.h>

namespace vw::client {

/// Says in plain Metal what the headset's layer wants drawn.
struct LayerReader {
    [[nodiscard]] static PipelineFactory::Formats formats_of(cp_layer_renderer_t layer);

    /// Once the drawable knows its depth range and where the head is.
    [[nodiscard]] static EyePicture picture_of(cp_drawable_t drawable);

    /// How many the chip fills for all eyes, which is less than the size of the picture when the edges are coarser.
    [[nodiscard]] static std::size_t pixels_of(cp_drawable_t drawable);
};

}  // namespace vw::client
