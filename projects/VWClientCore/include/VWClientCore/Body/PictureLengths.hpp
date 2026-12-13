#pragma once

#include <VWClientCore/Body/PersonFile.hpp>

#include <vector>

namespace vw::client {

/// How long the whole picture of each surface would be on the person, in metres. A pattern
/// that repeats, such as the pores of skin, needs it to have the same size everywhere.
class PictureLengths {
public:
    explicit PictureLengths(const PersonFile& file);

    /// 1 for a surface without triangles in the finest level.
    [[nodiscard]] float of(std::size_t surface) const { return metres_[surface]; }

private:
    std::vector<float> metres_;
};

}  // namespace vw::client
