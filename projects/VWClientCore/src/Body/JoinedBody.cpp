#include <VWClientCore/Body/JoinedBody.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace vw::client {

using avatar::Vector3;

namespace {

constexpr float kPlaceSteps = 65535.0F;
constexpr std::size_t kMaxPointsOfLevel = 0x10000;

/// How far anything of it is from its own point, at most.
Vector3 reach_of(const ThingMesh& thing) {
    const auto far = thing.low + thing.size;
    return {std::max(std::abs(thing.low.x), std::abs(far.x)), std::max(std::abs(thing.low.y), std::abs(far.y)),
            std::max(std::abs(thing.low.z), std::abs(far.z))};
}

JoinedBody::Place place_for(const ThingMesh& thing, const Vector3& low, const Vector3& size) {
    const auto reach = reach_of(thing);
    const auto half = size * 0.5F;
    const auto metres = std::max({reach.x / half.x, reach.y / half.y, reach.z / half.z, 1e-6F});
    return {.middle = low + half, .metres = metres};
}

/// Puts the points of things between those of a body.
class Moving {
public:
    Moving(const ThingMesh& thing, const JoinedBody::Place& place, const Vector3& low, const Vector3& size)
        : thing_(thing), place_(place), low_(low), size_(size) {}

    [[nodiscard]] PersonFile::Point moved(PersonFile::Point point, std::size_t bone, std::size_t first_surface) const {
        const auto along = [&](std::size_t axis, float thing_low, float thing_size, float middle, float low, float size) {
            const auto metres = thing_low + static_cast<float>(point.place[axis]) * thing_size / kPlaceSteps;
            const auto share = (middle + metres / place_.metres - low) / size;
            point.place[axis] = static_cast<std::uint16_t>(std::lround(std::clamp(share, 0.0F, 1.0F) * kPlaceSteps));
        };
        along(0, thing_.low.x, thing_.size.x, place_.middle.x, low_.x, size_.x);
        along(1, thing_.low.y, thing_.size.y, place_.middle.y, low_.y, size_.y);
        along(2, thing_.low.z, thing_.size.z, place_.middle.z, low_.z, size_.z);
        point.bones = {static_cast<std::uint8_t>(bone), 0, 0, 0};
        point.weights = {255, 0, 0, 0};
        point.surface = static_cast<std::uint16_t>(std::min(point.surface + 1U, thing_.surface_count) - 1U + first_surface);
        return point;
    }

private:
    const ThingMesh& thing_;
    const JoinedBody::Place& place_;
    Vector3 low_;
    Vector3 size_;
};

}  // namespace

BoneFrames::Frame JoinedBody::Place::bone(const BoneFrames::Frame& thing) const {
    auto moved = thing;
    for (std::size_t row = 0; row < moved.rows.size(); row += 4) {
        auto* const r = moved.rows.data() + row;
        for (std::size_t axis = 0; axis < 3; ++axis) {
            r[axis] *= metres;
        }
        r[3] -= r[0] * middle.x + r[1] * middle.y + r[2] * middle.z;
    }
    return moved;
}

JoinedBody JoinedBody::join(const PersonFile& person, std::span<const PersonFile::Point> points, const Vector3& low,
                            const Vector3& size, std::span<const ThingMesh* const> things) {
    things = things.first(std::min(things.size(), kMaxThings));
    JoinedBody joined;
    std::ranges::transform(things, std::back_inserter(joined.places),
                           [&](const ThingMesh* thing) { return place_for(*thing, low, size); });
    for (std::size_t number = 0; number < person.levels().size(); ++number) {
        const auto& old = person.levels()[number];
        auto level = old;
        level.points.first = static_cast<std::uint32_t>(joined.points.size());
        const auto own = points.subspan(old.points.first, old.points.count);
        joined.points.insert(joined.points.end(), own.begin(), own.end());

        /// Where the points of each thing begin in this level, for those that have room.
        std::vector<std::pair<const ThingMesh::Level*, std::size_t>> worn;
        auto first_surface = person.surfaces().size();
        for (std::size_t i = 0; i < things.size(); ++i) {
            const auto& thing = *things[i];
            if (!thing.levels.empty()) {
                const auto& mesh = thing.levels[std::min(number, thing.levels.size() - 1)];
                const auto first = joined.points.size() - level.points.first;
                if (first + mesh.points.size() <= kMaxPointsOfLevel) {
                    const Moving moving{thing, joined.places[i], low, size};
                    std::ranges::transform(mesh.points, std::back_inserter(joined.points), [&](const auto& point) {
                        return moving.moved(point, BoneFrames::kCount + i, first_surface);
                    });
                    worn.emplace_back(&mesh, first);
                }
            }
            first_surface += thing.surface_count;
        }
        level.points.count = static_cast<std::uint32_t>(joined.points.size()) - level.points.first;

        const auto join_part = [&](const PersonFile::Range& range, std::vector<std::uint16_t> ThingMesh::Level::*part) {
            const auto first = joined.indices.size();
            const auto triangles = std::span{person.indices()}.subspan(range.first, range.count);
            joined.indices.insert(joined.indices.end(), triangles.begin(), triangles.end());
            for (const auto& [mesh, first_point] : worn) {
                std::ranges::transform(mesh->*part, std::back_inserter(joined.indices), [&](std::uint16_t index) {
                    return static_cast<std::uint16_t>(index + first_point);
                });
            }
            return PersonFile::Range{static_cast<std::uint32_t>(first),
                                     static_cast<std::uint32_t>(joined.indices.size() - first)};
        };
        level.solid = join_part(old.solid, &ThingMesh::Level::solid);
        level.cut = join_part(old.cut, &ThingMesh::Level::cut);
        level.soft = join_part(old.soft, &ThingMesh::Level::soft);
        joined.levels.push_back(level);
    }
    return joined;
}

}  // namespace vw::client
