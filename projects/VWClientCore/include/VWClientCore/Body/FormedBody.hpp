#pragma once

#include <VWClientCore/Body/PersonFile.hpp>

#include <vector>

namespace vw::client {

/// A person after some sliders. These take the place of the same things of the
/// PersonFile; everything else of it, such as triangles and surfaces, still fits.
struct FormedBody {
    BodyShape shape;
    avatar::Vector3 low;
    avatar::Vector3 size;
    /// Larger for a larger head, whose eyelids have a longer way.
    float move_size;
    std::vector<PersonFile::Point> points;
};

}  // namespace vw::client
