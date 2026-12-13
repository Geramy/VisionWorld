#pragma once

#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Body/PersonFile.hpp>

#import <Metal/Metal.h>

#include <vector>

namespace vw::client {

/// All points of a person for SkinCanvas, as they know where lips and rosy cheeks are.
struct SkinMesh {
    SkinMesh(id<MTLDevice> device, const PersonFile& file)
        : levels(file.levels()), points(upload(device, file.points())), indices(upload(device, file.indices())) {}

    std::vector<PersonFile::Level> levels;
    id<MTLBuffer> points;
    id<MTLBuffer> indices;
};

}  // namespace vw::client
