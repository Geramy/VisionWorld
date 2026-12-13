#pragma once

#include <VWClientCore/Body/PersonFile.hpp>

#include <span>
#include <vector>

namespace vw::client {

/// Where the skin and the clothes of a person look to. The same point is there several
/// times where the pictures have seams; here it counts once.
class SurfaceNormals {
public:
    explicit SurfaceNormals(const PersonFile& person);

    /// For these places of all points, worked out from the triangles.
    [[nodiscard]] std::vector<avatar::Vector3> of(std::span<const avatar::Vector3> places) const;

    /// As PersonFile::Point::normal has it: the point where it meets an octahedron, laid flat.
    [[nodiscard]] static std::array<std::int16_t, 2> fold(const avatar::Vector3& normal);
    [[nodiscard]] static avatar::Vector3 unfold(const std::array<std::int16_t, 2>& folded);

private:
    const PersonFile& person_;
    std::vector<std::uint32_t> first_alike_;
};

}  // namespace vw::client
