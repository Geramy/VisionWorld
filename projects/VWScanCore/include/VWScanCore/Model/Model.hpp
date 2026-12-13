#pragma once

#include <VWShared/Avatar/Vector3.hpp>
#include <VWShared/Core/Bytes.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::scan {

/// What a file from elsewhere becomes, whatever its format was: metres with y up, and all
/// numbers checked by ModelCheck.
struct Model {
    struct Material {
        /// Red, green, blue and how solid it is. Not those of a screen but amounts of light.
        std::array<float, 4> color{1.0F, 1.0F, 1.0F, 1.0F};
        std::array<float, 3> glow{};
        float metal = 0.0F;
        float roughness = 1.0F;
        /// Places in `pictures`.
        std::optional<std::uint32_t> color_picture{};
        std::optional<std::uint32_t> normal_picture{};
        /// Roughness in green and the share of metal in blue, each times the number above.
        std::optional<std::uint32_t> surface_picture{};
        /// How much light of the sky reaches a point, in red.
        std::optional<std::uint32_t> shade_picture{};
        /// Where the picture is less solid than this, there is nothing. 0 for everywhere.
        float cut_below = 0.0F;
        bool is_see_through = false;
        bool has_two_sides = false;
    };

    /// Triangles with one material.
    struct Part {
        std::size_t first_corner = 0;
        std::size_t corner_count = 0;
        std::size_t material = 0;
    };

    struct Level {
        std::vector<avatar::Vector3> points;
        /// As many as points.
        std::vector<avatar::Vector3> normals;
        /// As many as points, from the upper left corner of the pictures.
        std::vector<std::array<float, 2>> picture_places;
        /// As many as points, or none. Amounts of light that the material is dyed with.
        std::vector<std::array<float, 3>> colors;
        /// Three for each triangle, against the clock when seen from outside.
        std::vector<std::uint32_t> corners;
        std::vector<Part> parts;

        [[nodiscard]] std::size_t triangles() const { return corners.size() / 3; }
    };

    /// The finest first.
    std::vector<Level> levels;
    std::vector<Material> materials;
    /// JPEG or PNG files.
    std::vector<ByteBuffer> pictures;
    /// How many the file speaks of that are not in it or cannot be read.
    std::size_t missing_pictures = 0;
    /// Bones or movements, which are left out.
    bool has_skeleton = false;
};

}  // namespace vw::scan
