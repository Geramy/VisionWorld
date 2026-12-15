#include "ModelFileWriter.hpp"

#include "../Model/Triangle.hpp"
#include "FlatDirection.hpp"

#include <VWScanCore/Model/ModelBox.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace vw::scan {
namespace {

std::uint16_t whole_share(float value, float low, float size) {
    return static_cast<std::uint16_t>(std::lround(std::clamp((value - low) / size, 0.0F, 1.0F) * 65535));
}

wire::ModelPlace wire_of(const ModelPack::Place& place) {
    return {place.page, place.corner[0], place.corner[1], place.size[0], place.size[1]};
}

std::vector<ModelFileWriter::Range> ranges_of(const Model& model) {
    std::vector<ModelFileWriter::Range> ranges(model.materials.size());
    std::vector<bool> is_used(ranges.size());
    for (const auto& level : model.levels) {
        for (const auto& part : level.parts) {
            auto& range = ranges[part.material];
            for (std::size_t i = part.first_corner; i < part.first_corner + part.corner_count; ++i) {
                const auto& place = level.picture_places[level.corners[i]];
                for (std::size_t axis = 0; axis < 2; ++axis) {
                    const float last = is_used[part.material] ? range.low[axis] + range.size[axis] : place[axis];
                    range.low[axis] = is_used[part.material] ? std::min(range.low[axis], place[axis]) : place[axis];
                    range.size[axis] = std::max(last, place[axis]) - range.low[axis];
                }
                is_used[part.material] = true;
            }
        }
    }
    for (auto& range : ranges) {
        std::ranges::transform(range.size, range.size.begin(), [](float size) { return std::max(size, 1e-6F); });
    }
    return ranges;
}

}  // namespace

ModelFileWriter::ModelFileWriter(const Model& model, const ModelPack& pack)
    : pack_(pack), ranges_(ranges_of(model)) {
    auto box = ModelBox::of(model.levels.front().points);
    for (const auto& level : model.levels) {
        const auto other = ModelBox::of(level.points);
        box.low = {std::min(box.low.x, other.low.x), std::min(box.low.y, other.low.y),
                   std::min(box.low.z, other.low.z)};
        box.high = {std::max(box.high.x, other.high.x), std::max(box.high.y, other.high.y),
                    std::max(box.high.z, other.high.z)};
    }
    const auto size = box.size();
    // Something flat still needs a depth to count in.
    const std::array low{box.low.x, box.low.y, box.low.z};
    const std::array sides{std::max(size.x, 1e-6F), std::max(size.y, 1e-6F), std::max(size.z, 1e-6F)};
    box_ = wire::ModelBounds{low, sides};
}

wire::ModelPoint ModelFileWriter::point(const Model::Level& from, std::uint32_t number, std::size_t material) const {
    const auto& at = from.points[number];
    const auto& low = *box_.low();
    const auto& size = *box_.size();
    const std::array place{whole_share(at.x, low[0], size[0]), whole_share(at.y, low[1], size[1]),
                           whole_share(at.z, low[2], size[2])};
    const auto& range = ranges_[material];
    const auto& in_picture = from.picture_places[number];
    const std::array picture{whole_share(in_picture[0], range.low[0], range.size[0]),
                             whole_share(in_picture[1], range.low[1], range.size[1])};
    std::uint32_t dye = 0xFFFFFFFF;
    if (!from.colors.empty()) {
        dye = 0xFF;
        for (std::size_t i = 3; i-- > 0;) {
            const float share = std::clamp(from.colors[number][i], 0.0F, 1.0F);
            dye = (dye << 8U) | static_cast<std::uint32_t>(std::lround(share * 255));
        }
    }
    return {place, static_cast<std::uint16_t>(material), FlatDirection::of(from.normals[number]), picture, dye};
}

ModelFileWriter::Level ModelFileWriter::level(const Model::Level& from) const {
    Level made;
    std::vector<std::size_t> order(from.parts.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    const auto way = [&](std::size_t part) {
        const auto& material = pack_.materials[from.parts[part].material];
        return std::pair{material.solidity, material.has_two_sides};
    };
    std::ranges::stable_sort(order, {}, way);
    std::map<std::pair<std::uint32_t, std::size_t>, std::uint32_t> known;
    double area = 0;
    for (const auto number : order) {
        const auto& part = from.parts[number];
        const auto first = static_cast<std::uint32_t>(made.corners.size());
        for (std::size_t i = part.first_corner; i < part.first_corner + part.corner_count; ++i) {
            const auto corner = from.corners[i];
            const auto [found, is_new] =
                known.try_emplace({corner, part.material}, static_cast<std::uint32_t>(made.points.size()));
            if (is_new) {
                made.points.push_back(point(from, corner, part.material));
                if (!from.vertex_parts.empty()) {
                    made.vertex_parts.push_back(corner < from.vertex_parts.size() ? from.vertex_parts[corner] : 0);
                }
            }
            made.corners.push_back(found->second);
            if (i % 3 == 0) {
                const Triangle triangle{from.points[corner], from.points[from.corners[i + 1]],
                                        from.points[from.corners[i + 2]]};
                const auto out = triangle.outward();
                area += std::hypot(out.x, out.y, out.z) / 2;
            }
        }
        const auto [solidity, has_two_sides] = way(number);
        const auto count = static_cast<std::uint32_t>(part.corner_count);
        auto* last = made.groups.empty() ? nullptr : &made.groups.back();
        if (last != nullptr && last->solidity() == static_cast<std::uint8_t>(solidity) &&
            (last->has_two_sides() != 0) == has_two_sides) {
            *last = {last->first_corner(), last->corner_count() + count, last->solidity(), last->has_two_sides()};
        } else {
            made.groups.emplace_back(first, count, static_cast<std::uint8_t>(solidity), has_two_sides ? 1 : 0);
        }
    }
    made.triangle_area = static_cast<float>(area / static_cast<double>(made.corners.size() / 3));
    return made;
}

wire::ModelMaterial ModelFileWriter::material(std::size_t number) const {
    const auto& from = pack_.materials[number];
    const auto& range = ranges_[number];
    return {from.tint,  from.glow,  from.cut_below,         from.roughness,
            from.metal, range.low,  range.size,             wire_of(from.color),
            wire_of(from.slope),    wire_of(from.mixed),    static_cast<std::uint8_t>(from.solidity),
            static_cast<std::uint8_t>(from.has_two_sides ? 1 : 0)};
}

std::array<float, 3> ModelFileWriter::unit_pivot(const avatar::Vector3& pivot) const {
    const auto& low = *box_.low();
    const auto& size = *box_.size();
    return {(pivot.x - low[0]) / size[0] - 0.5F, (pivot.y - low[1]) / size[1] - 0.5F,
            (pivot.z - low[2]) / size[2] - 0.5F};
}

std::array<float, 3> ModelFileWriter::unit_delta(const std::array<float, 3>& delta) const {
    const auto& size = *box_.size();
    return {delta[0] / size[0], delta[1] / size[1], delta[2] / size[2]};
}

}  // namespace vw::scan
