#include "ModelFileCheck.hpp"

#include <VWScanCore/Pack/PlaceBoard.hpp>

#include <algorithm>
#include <bit>
#include <cmath>

namespace vw::scan {
namespace {

using Pages = flatbuffers::Vector<const wire::ModelPage*>;

bool is_between(float value, float low, float high) {
    // False for what is no number.
    return value >= low && value <= high;
}

template <typename Numbers>
bool are_between(const Numbers& numbers, float low, float high) {
    return std::all_of(numbers.begin(), numbers.end(), [&](float value) { return is_between(value, low, high); });
}

bool is_good(const wire::ModelBounds& box, float longest) {
    return are_between(*box.low(), -longest, longest) && are_between(*box.size(), 0.0F, longest) &&
           std::ranges::all_of(*box.size(), [](float side) { return side > 0; });
}

bool is_good(const wire::ModelPage& page) {
    return std::has_single_bit(std::uint32_t{page.side()}) && page.side() >= PlaceBoard::kSmallestPage &&
           page.side() <= PlaceBoard::kLargest && page.is_color() <= 1;
}

bool are_good(const Pages* fine, const Pages& pages) {
    if (fine == nullptr) {
        return true;
    }
    if (fine->size() != pages.size()) {
        return false;
    }
    for (std::uint32_t i = 0; i < pages.size(); ++i) {
        const auto& one = *fine->Get(i);
        const auto& page = *pages.Get(i);
        if (one.side() != 0 && (one.side() != ModelFile::kFineSide || one.side() != 2 * page.side() ||
                                one.is_color() != page.is_color())) {
            return false;
        }
    }
    return true;
}

bool is_good(const wire::ModelPlace& place, const Pages& pages, bool is_color) {
    if (place.page() == ModelPack::Place::kNone) {
        return true;
    }
    if (place.page() >= pages.size() || (pages.Get(place.page())->is_color() != 0) != is_color) {
        return false;
    }
    const bool is_whole = place.width() == ModelPack::Place::kWhole && place.height() == ModelPack::Place::kWhole;
    return is_whole ? place.corner_x() == 0 && place.corner_y() == 0
                    : place.width() > 0 && place.height() > 0 && place.corner_x() + place.width() <= 65535 &&
                          place.corner_y() + place.height() <= 65535;
}

bool is_good(const wire::ModelMaterial& material, const Pages& pages) {
    constexpr float kFar = 10'000.0F;
    return are_between(*material.tint(), 0.0F, 1.0F) && are_between(*material.glow(), 0.0F, 100.0F) &&
           is_between(material.cut_below(), 0.0F, 1.0F) && is_between(material.roughness(), 0.0F, 1.0F) &&
           is_between(material.metal(), 0.0F, 1.0F) && are_between(*material.picture_low(), -kFar, kFar) &&
           are_between(*material.picture_size(), 0.0F, kFar) && is_good(material.color(), pages, true) &&
           is_good(material.slope(), pages, false) && is_good(material.mixed(), pages, false) &&
           material.solidity() <= static_cast<std::uint8_t>(ModelPack::Solidity::kSeeThrough) &&
           material.has_two_sides() <= 1;
}

bool is_good(const wire::ModelLevel& level, std::size_t materials) {
    if (level.points() == nullptr || level.corners() == nullptr || level.groups() == nullptr ||
        !is_between(level.triangle_area(), 0.0F, 1e6F)) {
        return false;
    }
    std::uint64_t next = 0;
    for (const auto* group : *level.groups()) {
        if (group->first_corner() != next || group->corner_count() == 0 || group->corner_count() % 3 != 0 ||
            group->solidity() > static_cast<std::uint8_t>(ModelPack::Solidity::kSeeThrough) ||
            group->has_two_sides() > 1) {
            return false;
        }
        next += group->corner_count();
    }
    const auto& points = *level.points();
    if (level.vertex_parts() != nullptr && level.vertex_parts()->size() != points.size()) {
        return false;
    }
    return next > 0 && next == level.corners()->size() &&
           std::ranges::all_of(*level.corners(), [&](std::uint32_t at) { return at < points.size(); }) &&
           std::ranges::all_of(points, [&](const auto* point) { return point->material() < materials; });
}

bool are_good_parts(const wire::ModelFile& file) {
    if (file.parts() != nullptr) {
        if (file.parts()->size() > 255) {
            return false;
        }
        for (const auto* part : *file.parts()) {
            if (part == nullptr || part->name() == nullptr || part->pivot() == nullptr ||
                part->pivot()->size() != 3 || !are_between(*part->pivot(), -10.0F, 10.0F)) {
                return false;
            }
        }
    }
    if (file.animations() != nullptr) {
        if (file.animations()->size() > 64) {
            return false;
        }
        for (const auto* anim : *file.animations()) {
            if (anim == nullptr || anim->name() == nullptr || !is_between(anim->duration(), 0.0F, 3600.0F) ||
                anim->tracks() == nullptr) {
                return false;
            }
            for (const auto* tr : *anim->tracks()) {
                if (tr == nullptr || tr->times() == nullptr || tr->times()->empty()) {
                    return false;
                }
                const auto n = tr->times()->size();
                if (tr->translations() != nullptr && tr->translations()->size() != n * 3) {
                    return false;
                }
                if (tr->rotations() != nullptr && tr->rotations()->size() != n * 4) {
                    return false;
                }
            }
        }
    }
    return true;
}

}  // namespace

bool ModelFileCheck::is_good(const wire::ModelFile& file, const ModelFile::Limits& limits) {
    const auto has = [](const auto* list, std::size_t most) { return list != nullptr && list->size() <= most; };
    if (file.box() == nullptr || !scan::is_good(*file.box(), limits.longest_side_metres) ||
        !has(file.pages(), limits.pages) || !has(file.materials(), limits.materials) ||
        !has(file.levels(), limits.levels) || file.levels()->size() == 0 || !are_good_parts(file)) {
        return false;
    }
    std::size_t corners = 0;
    for (const auto* level : *file.levels()) {
        corners += level->corners() != nullptr ? level->corners()->size() : 0;
    }
    return corners <= 3 * limits.triangles &&
           std::ranges::all_of(*file.pages(), [](const auto* page) { return scan::is_good(*page); }) &&
           are_good(file.fine_pages(), *file.pages()) &&
           std::ranges::all_of(*file.materials(),
                               [&](const auto* material) { return scan::is_good(*material, *file.pages()); }) &&
           std::ranges::all_of(*file.levels(),
                               [&](const auto* level) { return scan::is_good(*level, file.materials()->size()); });
}

}  // namespace vw::scan
