#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>
#include <VWClientCore/Body/Hanging.hpp>
#include <VWClientCore/Body/JoinedBody.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <vector>

namespace vw::client {

/// The mesh of somebody who wears things, in place of that of their model; see JoinedBody.
struct WornThings {
    /// Of these the person alone has so many points.
    std::size_t person_points = 0;
    std::vector<PersonFile::Level> levels;
    id<MTLBuffer> indices = nil;
    /// They count on after those of the model.
    std::vector<VWPersonSurface> surfaces;
    std::vector<JoinedBody::Place> places;
    /// Where each of them belongs.
    std::vector<Hanging> usual;
};

}  // namespace vw::client
