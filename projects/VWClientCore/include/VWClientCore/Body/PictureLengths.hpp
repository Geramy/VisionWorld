#pragma once

#include <VWClientCore/Body/PersonFile.hpp>

#include <vector>

namespace vw::client {

/// How long the whole picture of each surface would be on the person, in metres. A pattern
/// that repeats, such as the pores of skin, needs it to have the same size everywhere. A
/// picture is often drawn out more one way than the other.
class PictureLengths {
public:
    struct Lengths {
        float along_u = 1.0F;
        float along_v = 1.0F;
    };

    explicit PictureLengths(const PersonFile& file);

    /// 1 for a surface without triangles in the finest level.
    [[nodiscard]] Lengths of(std::size_t surface) const { return metres_[surface]; }

private:
    std::vector<Lengths> metres_;
};

}  // namespace vw::client
