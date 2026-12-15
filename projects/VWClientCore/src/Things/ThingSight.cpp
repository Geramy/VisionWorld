#include <VWClientCore/Things/ThingSight.hpp>

#include <VWClientCore/Things/ShapeMesh.hpp>
#include <VWClientCore/World/FrameTurn.hpp>
#include <VWLoose/Things/ModelMeshRay.hpp>
#include <VWLoose/Things/ThingBodyId.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <array>
#include <cmath>

namespace vw::client {
namespace {

using avatar::Vector3;

/// Far enough that rounding does not turn it.
constexpr float kAheadMetres = 64.0F;

struct LocalLook {
    LocalLook(const Sightline& look, const Scene& scene,
              const land::CityPlace& where)
        : city(where) {
        const things::CityFrame frame{where};
        from = frame.local(scene.at(look.at(0.0F)));
        way = (frame.local(scene.at(look.at(kAheadMetres))) - from) * (1.0F / kAheadMetres);
    }

    land::CityPlace city;
    Vector3 from;
    /// 1 metre long.
    Vector3 way;
};

const ShapeMesh& mesh_of(things::Shape shape) {
    static const std::array kMeshes{
        ShapeMesh{things::Shape::Box, 0}, ShapeMesh{things::Shape::Ball, 0},
        ShapeMesh{things::Shape::Cylinder, 0}, ShapeMesh{things::Shape::Cone, 0},
        ShapeMesh{things::Shape::Ramp, 0}};
    return kMeshes[static_cast<std::size_t>(shape) - 1];
}

bool passes_near(const LocalLook& look, const Vector3& middle, float radius) {
    const auto to = middle - look.from;
    const auto along = to.x * look.way.x + to.y * look.way.y + to.z * look.way.z;
    const auto beside = to - look.way * along;
    return along > -radius &&
           beside.x * beside.x + beside.y * beside.y + beside.z * beside.z <= radius * radius;
}

struct LocalHit {
    float metres = 0.0F;
    std::uint32_t part_id = 0;
    std::string part_name{};
};

std::optional<LocalHit> meet(const LocalLook& look, const things::Thing& thing, float within,
                             const loose::ModelMeshBank* meshes) {
    const auto middle = thing.pose.place.metres();
    const auto size = thing.form.size.metres();
    if (!passes_near(look, middle, std::hypot(size.x, size.y, size.z) / 2.0F)) {
        return std::nullopt;
    }
    if (thing.form.model && thing.collision != things::CollisionShape::Box && meshes != nullptr) {
        if (const auto entry = meshes->peek(thing.form.model->file)) {
            const auto hit =
                loose::ray_hits_model_mesh(*entry, thing, look.from, look.way * within);
            if (!hit) {
                return std::nullopt;
            }
            return LocalHit{.metres = hit->part * within,
                            .part_id = hit->part_id,
                            .part_name = std::string{entry->part_name(hit->part_id)}};
        }
    }
    const auto back = thing.pose.turn.rotation().inverse();
    const auto in_box = [&](const Vector3& way) {
        const auto turned = back.turn(way);
        return Vector3{turned.x / size.x, turned.y / size.y, turned.z / size.z};
    };
    const auto metres = mesh_of(thing.form.shape).meet(in_box(look.from - middle), in_box(look.way));
    return metres ? std::optional{LocalHit{.metres = *metres}} : std::nullopt;
}

}  // namespace

std::optional<ThingSight::Hit> ThingSight::nearest(const Sightline& look,
                                                   const Scene& scene,
                                                   const ThingsMoment& things, float within,
                                                   std::span<const ShownThing> loose,
                                                   const loose::ModelMeshBank* meshes) {
    std::optional<Hit> found;
    std::optional<LocalLook> local;
    things.for_each([&](const land::CityPlace& city, const things::Thing& thing) {
        if (thing.id == ThingId{}) {
            return;
        }
        if (!local || local->city != city) {
            local.emplace(look, scene, city);
        }
        auto tested = thing;
        if (tested.hold == things::Hold::Loose && !loose.empty()) {
            const auto body = loose::body_id_of(tested.id);
            for (const auto& shown : loose) {
                if (body && shown.thing == *body) {
                    const things::CityFrame frame{city};
                    tested.pose.place = things::ThingPlace::at(frame.local(position_of(shown.place)));
                    const auto q = (FrameTurn::of(frame.axes()).back() * shown.turn).normalized();
                    tested.pose.turn = things::ThingTurn::of({q.x, q.y, q.z, q.w});
                    break;
                }
            }
        }
        const auto limit = found ? found->metres : within;
        const auto hit = meet(*local, tested, limit, meshes);
        if (hit && hit->metres < limit) {
            found = Hit{.thing = {city, tested},
                        .metres = hit->metres,
                        .part_id = hit->part_id,
                        .part_name = hit->part_name};
        }
    });
    return found;
}

}  // namespace vw::client
