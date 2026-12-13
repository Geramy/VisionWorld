#pragma once

#include <VWNature/Shape/Drainage.hpp>
#include <VWNature/Shape/Relief.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw::nature {

/// The beds of all rivers of one area, and its lakes. Water never rises on its way to the
/// sea.
class Rivers {
public:
    /// A short straight stretch, downhill from its first end to its second. Places are
    /// metres from the corner of the area, heights metres above the sea. One of no length
    /// is a round piece of a lake.
    struct Reach {
        float x = 0.0F;
        float z = 0.0F;
        float next_x = 0.0F;
        float next_z = 0.0F;
        /// The surface of the water, and the height of the banks.
        float level = 0.0F;
        float next_level = 0.0F;
        float half_width = 0.0F;
        float next_half_width = 0.0F;
    };

    Rivers(const Relief& relief, const Drainage& drainage);
    /// With these and nothing else.
    Rivers(const Relief& relief, std::vector<Reach> reaches);

    /// `ground` with the beds cut into it, and their banks shaped.
    [[nodiscard]] double cut(double x, double z, double ground) const;

    /// The surface of the water at a place and up to `beyond` metres into its banks. Empty
    /// where there is none, or only water less than `narrowest` metres wide.
    [[nodiscard]] std::optional<double> level_at(double x, double z, double beyond,
                                                 double narrowest) const;

    [[nodiscard]] const std::vector<Reach>& reaches() const { return reaches_; }
    [[nodiscard]] double corner_x() const { return corner_x_; }
    [[nodiscard]] double corner_z() const { return corner_z_; }
    [[nodiscard]] std::size_t bytes() const;

    /// How deep the bed is below the banks.
    [[nodiscard]] static double depth(double half_width) {
        return 0.5 + 0.11 * std::min(half_width, 80.0);
    }

private:
    static constexpr double kPatchMetres = 64.0;

    /// The numbers of all reaches near a place.
    [[nodiscard]] std::span<const std::uint32_t> near(double from_corner_x, double from_corner_z) const;
    void index_reaches();

    double corner_x_;
    double corner_z_;
    std::size_t patches_per_side_;
    std::vector<Reach> reaches_;
    /// For each patch of land, where the numbers of its reaches begin.
    std::vector<std::uint32_t> first_of_patch_;
    std::vector<std::uint32_t> near_patch_;
};

}  // namespace vw::nature
