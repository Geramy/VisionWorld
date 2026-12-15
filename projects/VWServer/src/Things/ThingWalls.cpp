#include <VWServer/Things/ThingWalls.hpp>

#include <VWLoose/Things/ModelMeshRay.hpp>

#include <VWLand/Things/ThingCell.hpp>
#include <VWPhysics/Queries/ShapeRay.hpp>
#include <VWPhysics/Walking/Mover.hpp>
#include <VWShared/Movement/JumpArc.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

namespace vw::server {
namespace {

using avatar::Vector3;

/// Above the feet of somebody of life size: over what one can step on, and below the head of
/// somebody who ducks.
constexpr std::array kHeights{0.6F, 1.0F};
/// How far aside somebody may have run who was not heard for a while.
constexpr float kAroundMetres = 1.5F;
constexpr float kAroundMetresPerSecond = 3.5F;
constexpr float kMostAroundMetres = 40.0F;

[[nodiscard]] float distance_squared(const Vector3& point, const Vector3& from,
                                     const Vector3& way) {
    const auto dot = [](const Vector3& a, const Vector3& b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    };
    const auto to = point - from;
    const auto length = dot(way, way);
    const auto part = length > 0.0F ? std::clamp(dot(to, way) / length, 0.0F, 1.0F) : 0.0F;
    const auto beside = to - way * part;
    return dot(beside, beside);
}

}  // namespace

/// What is close to one step, in the frame of one city.
class ThingWalls::Near {
public:
    Near(const ThingWalls& walls, const land::ThingBook& book, AreaId city, const Vector3& from,
         const Vector3& to, float around)
        : walls_(walls) {
        constexpr float kCell = land::ThingCell::kTiles * land::Tile::kSizeMetres;
        // Half of the longest way through the largest thing.
        constexpr float kFurthest = 0.0009F * things::ThingSize::kLargest;
        const auto& cells = book.cells_of(city);
        const auto index = [&](float metres) {
            return std::clamp(static_cast<std::int32_t>(std::floor(metres / kCell)), 0,
                              land::ThingCell::kPerSide - 1);
        };
        const Vector3 low{std::min(from.x, to.x), 0.0F, std::min(from.z, to.z)};
        const Vector3 high{std::max(from.x, to.x), 0.0F, std::max(from.z, to.z)};
        const auto pad = kFurthest + around;
        for (auto z = index(low.z - pad); z <= index(high.z + pad); ++z) {
            const auto end = land::ThingCell{index(high.x + pad), z}.index();
            for (auto it = cells.lower_bound(land::ThingCell{index(low.x - pad), z}.index());
                 it != cells.end() && it->first <= end; ++it) {
                const auto x = static_cast<float>(it->first % land::ThingCell::kPerSide) * kCell;
                const auto reach = it->second.reach_metres + around;
                const auto beside = static_cast<float>(z) * kCell;
                if (high.x + reach >= x && low.x - reach <= x + kCell &&
                    high.z + reach >= beside && low.z - reach <= beside + kCell) {
                    add(book, it->second, from, to - from, around);
                }
            }
        }
    }

    [[nodiscard]] Way along(const Vector3& from, const Vector3& to, const MayPass& may_pass) const {
        auto worst = Way::Free;
        for (const auto* placed : things_) {
            const auto way = past(placed->thing, from, to);
            if (way != Way::Free && way > worst && !may_pass(*placed)) worst = way;
        }
        return worst;
    }
    [[nodiscard]] Way along(const std::array<Vector3, 4>& way, const MayPass& may_pass) const {
        for (std::size_t i = 0; i < 2; ++i)
            if (along(way[i], way[i + 1], may_pass) != Way::Free) return Way::Through;
        return along(way[2], way[3], may_pass);
    }

private:
    void add(const land::ThingBook& book, const land::ThingBook::Cell& cell, const Vector3& from,
             const Vector3& way, float around) {
        for (const auto id : cell.things) {
            const auto& placed = *book.things().find(id);
            if (placed.thing.hold != things::Hold::Fixed) continue;
            const auto wide = placed.thing.form.reach_metres() + around;
            if (distance_squared(placed.thing.pose.place.metres(), from, way) <= wide * wide) {
                things_.push_back(&placed);
            }
        }
    }

    [[nodiscard]] Way past(const things::Thing& thing, const Vector3& from,
                           const Vector3& to) const {
        const auto middle = thing.pose.place.metres();
        const auto wide = thing.form.reach_metres();
        if (distance_squared(middle, from, to - from) > wide * wide) return Way::Free;
        if (thing.form.model && thing.collision != things::CollisionShape::Box && walls_.meshes_) {
            if (const auto entry = walls_.meshes_->find(thing.form.model->file)) {
                const auto way = to - from;
                const auto skip = walls_.part_masks_ ? walls_.part_masks_(thing.id) : 0U;
                const auto hit = loose::ray_hits_model_mesh(*entry, thing, from, way, skip);
                if (!hit) return Way::Free;
                if (-way.y > 2.0F * std::hypot(way.x, way.z)) {
                    const auto& n = hit->normal;
                    if (n.y < physics::Mover::kFlatEnough * std::hypot(n.x, n.y, n.z))
                        return Way::Free;
                }
                return Way::Through;
            }
        }
        const auto size = thing.form.size.metres();
        const auto back = thing.pose.turn.rotation().inverse();
        const auto& form = walls_.forms_[static_cast<std::size_t>(thing.form.shape) - 1];
        const auto in_form = [&](const Vector3& point) {
            const auto turned = back.turn(point - middle);
            return physics::Real3{turned.x / size.x, turned.y / size.y, turned.z / size.z} -
                   form.middle;
        };
        const auto start = in_form(from), end = in_form(to);
        const auto hulls = walls_.world_->hulls();
        const auto hit =
            physics::ShapeRay::cast(form.shape, hulls, form.turn, {start, end - start});
        if (!hit) return Way::Free;
        const auto way = to - from;
        if (-way.y > 2.0F * std::hypot(way.x, way.z)) {
            const auto out = thing.pose.turn.rotation().turn(
                {hit->normal.x / size.x, hit->normal.y / size.y, hit->normal.z / size.z});
            if (out.y < physics::Mover::kFlatEnough * std::hypot(out.x, out.y, out.z))
                return Way::Free;
        }
        return physics::ShapeRay::cast(form.shape, hulls, form.turn, {end, start - end})
                   ? Way::Through
                   : Way::Inside;
    }

    const ThingWalls& walls_;
    std::vector<const land::PlacedThing*> things_;
};

ThingWalls::ThingWalls() {
    physics::Catalogue catalogue;
    loose::PlacedShapes::add_to(catalogue);
    world_ = std::make_unique<physics::WorldState>(std::move(catalogue),
                                                   physics::Settings{.most_bodies = 1});
    loose::PlacedShapes shapes;
    for (std::size_t i = 0; i < forms_.size(); ++i) {
        const auto solid =
            shapes.solid(*world_, {.shape = static_cast<things::Shape>(i + 1),
                                   .size = things::ThingSize::cube(1'000)});
        forms_[i] = {world_->shape_of(solid->kind), solid->middle, solid->turn};
    }
}

ThingWalls::Way ThingWalls::look_in(const land::ThingBook& book, AreaId city, const Vector3& from,
                                    const Vector3& to, const Step& step,
                                    const MayPass& may_pass) const {
    const Near near{*this, book, city, from, to, kHeights.back() * step.scale};
    auto way = Way::Free;
    for (const auto height : kHeights) {
        const Vector3 above{0.0F, height * step.scale, 0.0F};
        way = std::max(way, near.along(from + above, to + above, may_pass));
    }
    return way == Way::Through ? look_around(book, city, from, to, step, may_pass) : way;
}

/// Moves get lost, so the straight line may cut a corner that they walked around.
ThingWalls::Way ThingWalls::look_around(const land::ThingBook& book, AreaId city,
                                        const Vector3& from, const Vector3& to, const Step& step,
                                        const MayPass& may_pass) const {
    const auto way = to - from;
    const auto level = std::hypot(way.x, way.z);
    const auto around =
        std::min(kAroundMetres + kAroundMetresPerSecond * step.seconds, kMostAroundMetres) *
        step.scale;
    const Near near{*this, book, city, from, to, around + kHeights.back() * step.scale};
    const auto jump = JumpArc::height(step.scale);
    std::vector<std::array<Vector3, 2>> corners{
        {from, {to.x, from.y, to.z}},
        {from, {from.x, to.y, from.z}},
        {from + Vector3{0.0F, jump, 0.0F}, {to.x, std::max(from.y + jump, to.y), to.z}}};
    const auto side = level > 0.0F ? Vector3{-way.z / level, 0.0F, way.x / level}
                                   : Vector3{1.0F, 0.0F, 0.0F};
    constexpr std::array kParts{0.1F, 0.25F, 0.5F, 1.0F};
    for (const auto part : kParts) {
        for (const auto metres : {part * around, -part * around}) {
            corners.push_back({from + side * metres, to + side * metres});
        }
    }
    for (const auto& [first, second] : corners) {
        auto found = Way::Free;
        for (const auto height : kHeights) {
            const Vector3 above{0.0F, height * step.scale, 0.0F};
            found = std::max(found, near.along({from + above, first + above, second + above,
                                                to + above}, may_pass));
        }
        if (found != Way::Through) {
            return found;
        }
    }
    return Way::Through;
}

bool ThingWalls::let_on(PlayerSession& who, const wire::Move& move, TimePoint now,
                        const land::LandBooks& books, const MayPass& may_pass) const {
    const auto way =
        look_at(books,
                {.from = who.came_from(),
                 .to = move.position(),
                 .scale = who.avatar().scale(),
                 .seconds = std::chrono::duration<float>(now - who.last_moved_at()).count()},
                may_pass);
    if (way == Way::Free) {
        who.came_from(move.position());
    }
    return way != Way::Through;
}

ThingWalls::Way ThingWalls::look_at(const land::LandBooks& books, const Step& step,
                                    const MayPass& may_pass) const {
    const auto* here = books.land.sites().at(step.to);
    const auto* there = books.land.sites().at(step.from);
    auto worst = Way::Free;
    for (const auto* site : {here, there}) {
        if (site == nullptr) {
            continue;
        }
        const auto city = site->ground.areas().front()->city;
        if (!books.things.cells_of(city).empty()) {
            worst = std::max(worst, look_in(books.things, city, site->frame.local(step.from),
                                            site->frame.local(step.to), step, may_pass));
        }
        if (here == there) {
            break;
        }
    }
    return worst;
}

}  // namespace vw::server
