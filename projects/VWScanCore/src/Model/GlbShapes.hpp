#pragma once

#include "GlbLists.hpp"
#include "GlbLooks.hpp"
#include "GlbPlace.hpp"

#include <cstddef>
#include <map>
#include <vector>

namespace vw::scan {

/// Puts the triangles of a .glb file into a model, those with the same material together.
class GlbShapes {
public:
    /// Both must outlive this.
    GlbShapes(const GlbData& data, Model& model)
        : data_(data), model_(model), lists_(data), looks_(data, model) {}

    void add_mesh(std::size_t mesh, std::size_t level, const GlbPlace& place,
                  std::uint8_t part_id = 0);
    /// Once all meshes are there.
    void finish();

private:
    using Corners = std::vector<std::uint32_t>;

    void add_part(const flexbuffers::Map& part, std::size_t level, const GlbPlace& place,
                  std::uint8_t part_id);
    /// Three for each triangle, or none for points and lines.
    [[nodiscard]] Corners corners_of(const flexbuffers::Map& part, std::size_t points) const;
    /// Stops when there are too many.
    void count(std::size_t points, std::size_t corners);

    const GlbData& data_;
    Model& model_;
    GlbLists lists_;
    GlbLooks looks_;
    /// By the number of the material, for each level.
    std::vector<std::map<std::size_t, Corners>> corners_;
    std::size_t points_ = 0;
    std::size_t corner_count_ = 0;
};

}  // namespace vw::scan
