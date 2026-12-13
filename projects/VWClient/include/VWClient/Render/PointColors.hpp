#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>
#include <VWClient/Render/PictureLibrary.hpp>
#include <VWClientCore/Look/PersonColors.hpp>

#import <Metal/Metal.h>

#include <span>
#include <vector>

namespace vw::client {

/// Finds out which color a person has at each point, which the pictures say. Only the
/// graphics chip can read those.
class PointColors {
public:
    /// `pictures` is closed and has to outlive it.
    PointColors(id<MTLDevice> device, id<MTLLibrary> library, const PictureLibrary& pictures);

    /// For the first `count` points. Waits until they are known.
    [[nodiscard]] std::vector<PersonColors::Seen> of(id<MTLBuffer> points, std::size_t count,
                                                     std::span<const VWPersonSurface> surfaces) const;

private:
    const PictureLibrary& pictures_;
    id<MTLCommandQueue> queue_;
    id<MTLComputePipelineState> pipeline_;
};

}  // namespace vw::client
