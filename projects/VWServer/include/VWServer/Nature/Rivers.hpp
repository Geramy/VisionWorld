#pragma once

#include <VWServer/Nature/Drainage.hpp>
#include <VWServer/Nature/Relief.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::server {

/// The beds of all rivers of one area. A bed never rises on its way to the sea.
class Rivers {
public:
    /// A short straight stretch, downhill from its first end to its second. Places are
    /// metres from the corner of the area, heights metres above the sea.
    struct Reach {
        float x = 0.0F;
        float z = 0.0F;
        float next_x = 0.0F;
        float next_z = 0.0F;
        /// The height of the banks, where the water will stand.
        float level = 0.0F;
        float next_level = 0.0F;
        float half_width = 0.0F;
        float next_half_width = 0.0F;
    };

    Rivers(const Relief& relief, const Drainage& drainage);

    /// `ground` with the beds cut into it, and their banks shaped.
    [[nodiscard]] double cut(double x, double z, double ground) const;

    [[nodiscard]] const std::vector<Reach>& reaches() const { return reaches_; }
    [[nodiscard]] double corner_x() const { return corner_x_; }
    [[nodiscard]] double corner_z() const { return corner_z_; }
    [[nodiscard]] std::size_t bytes() const;

    /// How deep the bed is below the banks.
    [[nodiscard]] static double depth(double half_width) { return 0.5 + 0.11 * half_width; }

private:
    static constexpr double kPatchMetres = 64.0;

    void index_reaches();

    double corner_x_;
    double corner_z_;
    std::size_t patches_per_side_;
    std::vector<Reach> reaches_;
    /// For each patch of land, where the numbers of its reaches begin.
    std::vector<std::uint32_t> first_of_patch_;
    std::vector<std::uint32_t> near_patch_;
};

}  // namespace vw::server
