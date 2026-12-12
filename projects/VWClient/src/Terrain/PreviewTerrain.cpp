#include <VWClient/Terrain/PreviewTerrain.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr float kCellMetres = PreviewTerrain::kSizeMetres / PreviewTerrain::kCellsPerSide;
constexpr std::uint32_t kVerticesPerSide = PreviewTerrain::kCellsPerSide + 1;

float smooth_step(float from, float to, float value) {
    const auto t = std::clamp((value - from) / (to - from), 0.0F, 1.0F);
    return t * t * (3.0F - 2.0F * t);
}

float lattice(float x, float z) {
    const auto value = std::sin(x * 127.1F + z * 311.7F) * 4375.85F;
    return value - std::floor(value);
}

/// Smooth random values from 0 to 1, one hill per unit.
float noise(float x, float z) {
    const auto cell_x = std::floor(x);
    const auto cell_z = std::floor(z);
    const auto tx = smooth_step(0.0F, 1.0F, x - cell_x);
    const auto tz = smooth_step(0.0F, 1.0F, z - cell_z);
    return std::lerp(
        std::lerp(lattice(cell_x, cell_z), lattice(cell_x + 1, cell_z), tx),
        std::lerp(lattice(cell_x, cell_z + 1), lattice(cell_x + 1, cell_z + 1), tx), tz);
}

float rolling_hills(float x, float z) {
    return 14.0F * (noise(x * 0.012F, z * 0.012F) - 0.5F) +
           5.0F * (noise(x * 0.035F + 9.0F, z * 0.035F) - 0.5F);
}

/// A range to the north, so it is the first thing a new visitor sees. Folding
/// noise around its middle makes ridges; each finer layer roughens them.
float mountains(float x, float z) {
    auto height = 0.0F;
    auto strength = 120.0F;
    auto frequency = 0.0065F;
    for (int layer = 0; layer < 4; ++layer) {
        const auto ridge = 1.0F - std::abs(2.0F * noise(x * frequency, z * frequency) - 1.0F);
        height += strength * ridge * ridge;
        strength *= 0.42F;
        frequency *= 2.1F;
    }
    return height * smooth_step(-130.0F, -400.0F, z);
}

/// The land falls away to the east, into the sea.
float coast(float x) {
    return -32.0F * smooth_step(30.0F, 190.0F, x);
}

}  // namespace

PreviewTerrain::PreviewTerrain() {
    add_vertices();
    add_indices();
}

float PreviewTerrain::height_at(float x, float z) {
    constexpr auto kDropFromTheStartingHill = -9.0F;
    const auto landscape =
        kDropFromTheStartingHill + rolling_hills(x, z) + mountains(x, z) + coast(x);
    return landscape * smooth_step(5.0F, 60.0F, std::hypot(x, z));
}

VWTerrainVertex PreviewTerrain::surface_at(float x, float z) {
    const auto left = std::floor(x / kCellMetres) * kCellMetres;
    const auto near = std::floor(z / kCellMetres) * kCellMetres;
    const auto across = (x - left) / kCellMetres;
    const auto along = (z - near) / kCellMetres;

    // The two triangles of a cell meet on the line from its far left corner to
    // its near right one. Each slope comes from the sides of the triangle.
    const auto near_right = height_at(left + kCellMetres, near);
    const auto far_left = height_at(left, near + kCellMetres);
    const bool in_first = across + along < 1.0F;
    const auto corner =
        in_first ? height_at(left, near) : height_at(left + kCellMetres, near + kCellMetres);
    const auto rise_x = in_first ? near_right - corner : corner - far_left;
    const auto rise_z = in_first ? far_left - corner : corner - near_right;
    const auto height = in_first ? corner + rise_x * across + rise_z * along
                                 : corner - rise_x * (1.0F - across) - rise_z * (1.0F - along);
    const simd_float3 normal{-rise_x, kCellMetres, -rise_z};
    return {{x, height, z}, simd_normalize(normal)};
}

void PreviewTerrain::add_vertices() {
    vertices_.reserve(std::size_t{kVerticesPerSide} * kVerticesPerSide);
    for (std::uint32_t row = 0; row < kVerticesPerSide; ++row) {
        for (std::uint32_t column = 0; column < kVerticesPerSide; ++column) {
            const auto x = static_cast<float>(column) * kCellMetres - kSizeMetres / 2;
            const auto z = static_cast<float>(row) * kCellMetres - kSizeMetres / 2;
            const simd_float3 normal{height_at(x - 1, z) - height_at(x + 1, z), 2.0F,
                                     height_at(x, z - 1) - height_at(x, z + 1)};
            vertices_.push_back({{x, height_at(x, z), z}, simd_normalize(normal)});
        }
    }
}

void PreviewTerrain::add_indices() {
    indices_.reserve(std::size_t{kCellsPerSide} * kCellsPerSide * 6);
    for (std::uint32_t row = 0; row < kCellsPerSide; ++row) {
        for (std::uint32_t column = 0; column < kCellsPerSide; ++column) {
            const auto near_left = row * kVerticesPerSide + column;
            const auto far_left = near_left + kVerticesPerSide;
            indices_.insert(indices_.end(), {near_left, far_left, near_left + 1, near_left + 1,
                                             far_left, far_left + 1});
        }
    }
}

}  // namespace vw::client
