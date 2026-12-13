#include <VWFrameTimes/Models/SampleModel.hpp>

#include <VWClientCore/Mesh/TriangleOrder.hpp>
#include <VWFiles/Shelf/FileName.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>

namespace vw::frame_times {
namespace {

using Shape = SampleModel::Shape;
using Wishes = SampleModel::Wishes;

struct Grid {
    std::size_t columns;
    std::size_t rows;

    static Grid of(std::size_t triangles, Shape shape) {
        // A ball is twice as far around as from pole to pole.
        const std::size_t wide = shape == Shape::Ball ? 2 : 1;
        const auto rows = static_cast<std::size_t>(std::lround(std::sqrt(static_cast<double>(triangles) / 2.0 / static_cast<double>(wide))));
        return {rows * wide, std::max<std::size_t>(rows, 2)};
    }
};

struct Point {
    avatar::Vector3 place;
    avatar::Vector3 normal;
};

/// `across` and `down` are shares. `depth` is where a sheet lies, from 0 at the back to 1.
Point point_at(Shape shape, float across, float down, float depth) {
    constexpr auto kPi = std::numbers::pi_v<float>;
    if (shape == Shape::Sheet) {
        return {{across - 0.5F, 0.5F - down, depth - 0.5F}, {0.0F, 0.0F, 1.0F}};
    }
    const float around = across * 2.0F * kPi;
    const float below = down * kPi;
    const avatar::Vector3 out{std::sin(below) * std::sin(around), std::cos(below), std::sin(below) * std::cos(around)};
    const float radius = 0.48F + 0.02F * std::sin(around * 7.0F) * std::sin(below * 5.0F);
    return {{out.x * radius, out.y * radius, out.z * radius}, out};
}

/// Adds one sheet or ball to `level`, cut into tiles with a material each.
void add(scan::Model::Level& level, const Wishes& wishes, std::size_t triangles, float depth) {
    const auto grid = Grid::of(triangles, wishes.shape);
    const auto first = static_cast<std::uint32_t>(level.points.size());
    for (std::size_t row = 0; row <= grid.rows; ++row) {
        for (std::size_t column = 0; column <= grid.columns; ++column) {
            const auto across = static_cast<float>(column) / static_cast<float>(grid.columns);
            const auto down = static_cast<float>(row) / static_cast<float>(grid.rows);
            const auto point = point_at(wishes.shape, across, down, depth);
            level.points.push_back(point.place);
            level.normals.push_back(point.normal);
            level.picture_places.push_back({across, down});
        }
    }
    const auto tiles = static_cast<std::size_t>(std::ceil(std::sqrt(static_cast<double>(wishes.materials))));
    std::vector<std::vector<std::uint32_t>> of_material(wishes.materials);
    for (std::size_t row = 0; row < grid.rows; ++row) {
        for (std::size_t column = 0; column < grid.columns; ++column) {
            const auto tile = row * tiles / grid.rows * tiles + column * tiles / grid.columns;
            const auto a = first + static_cast<std::uint32_t>(row * (grid.columns + 1) + column);
            const auto b = a + static_cast<std::uint32_t>(grid.columns + 1);
            auto& corners = of_material[tile % wishes.materials];
            corners.insert(corners.end(), {a, b, a + 1, a + 1, b, b + 1});
        }
    }
    for (std::size_t material = 0; material < of_material.size(); ++material) {
        auto& corners = of_material[material];
        if (wishes.corners == SampleModel::Corners::Ordered) {
            client::TriangleOrder::improve(std::span{corners});
        }
        if (!corners.empty()) {
            level.parts.push_back({level.corners.size(), corners.size(), material});
            level.corners.insert(level.corners.end(), corners.begin(), corners.end());
        }
    }
}

void part_points(scan::Model::Level& level) {
    const auto shared = level;
    level.points.clear();
    level.normals.clear();
    level.picture_places.clear();
    for (auto& corner : level.corners) {
        level.points.push_back(shared.points[corner]);
        level.normals.push_back(shared.normals[corner]);
        level.picture_places.push_back(shared.picture_places[corner]);
        corner = static_cast<std::uint32_t>(level.points.size() - 1);
    }
}

}  // namespace

scan::Model SampleModel::model_of(const Wishes& wishes) {
    scan::Model model;
    model.materials.resize(wishes.materials);
    auto triangles = wishes.triangles;
    for (std::size_t version = 0; version < wishes.versions; ++version) {
        auto& level = model.levels.emplace_back();
        for (std::size_t layer = 0; layer < wishes.layers; ++layer) {
            add(level, wishes, triangles, static_cast<float>(layer) / static_cast<float>(wishes.layers));
        }
        if (wishes.corners == SampleModel::Corners::NotShared) {
            part_points(level);
        }
        triangles /= 4;
    }
    return model;
}

scan::ModelPack SampleModel::pack_of(const Wishes& wishes) {
    using Place = scan::ModelPack::Place;
    // Only their number counts here. How large they really are is up to ModelTimes.
    constexpr std::uint32_t kSide = 128;
    scan::ModelPack pack;
    for (std::size_t i = 0; i < wishes.pages * (wishes.has_slopes ? 2U : 1U); ++i) {
        pack.pages.push_back({.is_color = i < wishes.pages, .sizes = {{.width = kSide, .height = kSide, .points = {}}}});
    }
    for (std::size_t i = 0; i < wishes.materials; ++i) {
        auto& material = pack.materials.emplace_back();
        material.solidity = wishes.solidity;
        material.cut_below = wishes.solidity == scan::ModelPack::Solidity::kCut ? 0.5F : 0.0F;
        material.roughness = 0.6F;
        if (wishes.solidity == scan::ModelPack::Solidity::kSeeThrough) {
            material.tint[3] = 0.5F;
        }
        if (wishes.pages > 0) {
            const auto page = static_cast<std::uint16_t>(i % wishes.pages);
            material.color = Place{.page = page};
            if (wishes.has_slopes) {
                material.slope = Place{.page = static_cast<std::uint16_t>(page + wishes.pages)};
            }
        }
    }
    return pack;
}

namespace {

std::vector<Sha256::Digest> names_of(const scan::ModelPack& pack) {
    std::vector<Sha256::Digest> names(pack.pages.size());
    for (std::size_t i = 0; i < names.size(); ++i) {
        names[i].front() = static_cast<std::uint8_t>(i);
    }
    return names;
}

scan::ModelFile file_of(const Wishes& wishes) {
    // Far more than an import may have, as the limits are what is looked for.
    constexpr auto kAll = std::numeric_limits<std::size_t>::max() / 8;
    const auto pack = SampleModel::pack_of(wishes);
    const auto bytes = scan::ModelFile::write(SampleModel::model_of(wishes), pack, names_of(pack));
    return scan::ModelFile::read(bytes, {.triangles = kAll, .levels = kAll, .pages = kAll, .materials = kAll}).value();
}

}  // namespace

SampleModel::SampleModel(const Wishes& wishes) : file_(file_of(wishes)) {
    for (const auto& name : names_of(pack_of(wishes))) {
        pages_.push_back(files::FileName::of(name));
    }
}

}  // namespace vw::frame_times
