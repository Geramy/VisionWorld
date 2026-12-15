#pragma once

#include <VWClientCore/Loose/ShownThing.hpp>
#include <VWClientCore/Movement/HandPlaces.hpp>
#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Options/Sightline.hpp>
#include <VWClientCore/Things/ThingAnimBook.hpp>
#include <VWClientCore/Things/ThingSight.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWClientCore/World/FrameTurn.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWLoose/Things/ModelMeshBank.hpp>
#include <VWLoose/Things/ThingBodyId.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>
#include <VWShared/Things/ThingAnim.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>

namespace vw::client {

/// Tracks physical left/right headset hands (and close-range pointer drags) grabbing script-defined
/// named mesh controls such as a helicopter's `CyclicStick` or `CollectiveLever`.
class PartHandControl {
public:
    using SendFn = std::function<void(things::ThingClick)>;

    /// Full physical hand travel (metres) that maps to 1.0 deflection on joystick / lever / dial.
    static constexpr float kJoystickThrowMetres = 0.14F;
    static constexpr float kLeverThrowMetres = 0.22F;
    static constexpr float kDialThrowMetres = 0.12F;
    static constexpr float kRayGrabMetres = 2.2F;
    static constexpr float kSendIntervalSec = 1.0F / 30.0F;

    void update(PinchClaims& claims, const HandPlaces* hands, const RoomPlacement& room,
                const Scene& scene, const ThingsMoment& things, std::span<const ShownThing> loose,
                const loose::ModelMeshBank* meshes, ThingAnimBook& anims, bool is_paused,
                float seconds, const SendFn& send) {
        if (meshes == nullptr) { return; }
        auto step_slot = [&](std::size_t idx, Hand match, const std::optional<wire::Vec3>& room_hand) {
            auto& g = grabs_[idx];
            const auto hand_scene = room_hand ? std::optional{to_scene(room, *room_hand)} : std::nullopt;
            if (g.active) {
                const auto active_pinch = find_pinch(claims.claimed(), g.pinch);
                if (is_paused || !active_pinch) {
                    release(g, anims, send);
                    return;
                }
                const auto pose = find_thing_pose(g.thing, things, scene, loose);
                if (!pose) { release(g, anims, send); return; }
                const auto cur = hand_scene ? *hand_scene : ray_point(room, *active_pinch, g.ray_depth);
                const auto delta_scene = physics::Real3{cur.x() - g.origin_scene.x(),
                                                        cur.y() - g.origin_scene.y(),
                                                        cur.z() - g.origin_scene.z()};
                const auto local = pose->scene_to_local(delta_scene);
                float vx = 0.0F, vy = 0.0F;
                apply_throw(g, local, vx, vy, anims);
                g.since_send += seconds;
                if (g.since_send >= kSendIntervalSec &&
                    (std::fabs(vx - g.last_x) > 0.015F || std::fabs(vy - g.last_y) > 0.015F)) {
                    g.since_send = 0.0F; g.last_x = vx; g.last_y = vy;
                    if (send) { send({g.thing, g.part_id, g.part_name, "control", vx, vy}); }
                }
                return;
            }
            if (is_paused) { return; }
            const auto pinch = find_hand_pinch(claims.unclaimed(), match, idx == 1);
            if (!pinch || pinch->area != 0) { return; }
            if (auto found = find_target(*pinch, hand_scene, room, scene, things, loose, meshes, anims)) {
                claims.claim(pinch->number, "part-control");
                g = *found;
                g.active = true;
                g.pinch = pinch->number;
                if (send) { send({g.thing, g.part_id, g.part_name, "control", g.last_x, g.last_y}); }
            }
        };
        step_slot(0, Hand::Left, hands != nullptr ? hands->left : std::nullopt);
        step_slot(1, Hand::Right, hands != nullptr ? hands->right : std::nullopt);
    }

    [[nodiscard]] bool is_holding() const { return grabs_[0].active || grabs_[1].active; }

private:
    struct Grab {
        bool active = false;
        std::uint32_t pinch = 0;
        ThingId thing{};
        std::uint32_t part_id = 0;
        std::string part_name{};
        things::PartControl control{};
        wire::Vec3 origin_scene{};
        float ray_depth = 0.8F, start_x = 0.0F, last_x = 0.0F, last_y = 0.0F, since_send = 0.0F;
    };
    struct ThingPose {
        wire::Vec3 center{};
        physics::Real3 ax_x{}, ax_y{}, ax_z{}, size{};
        [[nodiscard]] physics::Real3 local_to_scene(const physics::Real3& v) const {
            return {ax_x.x * v.x + ax_y.x * v.y + ax_z.x * v.z,
                    ax_x.y * v.x + ax_y.y * v.y + ax_z.y * v.z,
                    ax_x.z * v.x + ax_y.z * v.y + ax_z.z * v.z};
        }
        [[nodiscard]] physics::Real3 scene_to_local(const physics::Real3& v) const {
            return {ax_x.dot(v), ax_y.dot(v), ax_z.dot(v)};
        }
    };

    [[nodiscard]] static wire::Vec3 to_scene(const RoomPlacement& room, const wire::Vec3& r) {
        const auto w = room.to_world({.x = r.x(), .z = r.z(), .yaw = 0.0F});
        return {w.x, room.height() + r.y(), w.z};
    }
    [[nodiscard]] static wire::Vec3 ray_point(const RoomPlacement& room, const Pinch& pinch, float dist) {
        return pinch.ray ? Sightline{*pinch.ray, room}.at(dist) : to_scene(room, {pinch.x, pinch.y, pinch.z});
    }
    [[nodiscard]] static std::optional<ThingPose> find_thing_pose(
        ThingId id, const ThingsMoment& things, const Scene& scene, std::span<const ShownThing> loose) {
        std::optional<ThingPose> out;
        things.for_each([&](const land::CityPlace& city, const things::Thing& thing) {
            if (!out && thing.id == id) { out = pose_of(city, thing, scene, loose); }
        });
        return out;
    }
    [[nodiscard]] static ThingPose pose_of(const land::CityPlace& city, const things::Thing& thing,
                                           const Scene& scene, std::span<const ShownThing> loose) {
        const things::CityFrame frame{city};
        wire::Vec3 center = scene.from(frame.world(thing.pose.place));
        const auto q = thing.pose.turn.rotation();
        physics::Turn local_q{q.x, q.y, q.z, q.w};
        if (thing.hold == things::Hold::Loose && !loose.empty()) {
            if (const auto body = loose::body_id_of(thing.id)) {
                for (const auto& shown : loose) {
                    if (shown.thing == *body) {
                        center = scene.from(position_of(shown.place));
                        local_q = (FrameTurn::of(frame.axes()).back() * shown.turn).normalized();
                        break;
                    }
                }
            }
        }
        const wire::Vec3 o = scene.from(frame.world(things::ThingPlace::at({0.0F, 0.0F, 0.0F})));
        const wire::Vec3 dx = scene.from(frame.world(things::ThingPlace::at({1.0F, 0.0F, 0.0F})));
        const wire::Vec3 dy = scene.from(frame.world(things::ThingPlace::at({0.0F, 1.0F, 0.0F})));
        const wire::Vec3 dz = scene.from(frame.world(things::ThingPlace::at({0.0F, 0.0F, 1.0F})));
        auto map_dir = [&](physics::Real3 d) -> physics::Real3 {
            const auto r = local_q.apply(d);
            return {(dx.x() - o.x()) * r.x + (dy.x() - o.x()) * r.y + (dz.x() - o.x()) * r.z,
                    (dx.y() - o.y()) * r.x + (dy.y() - o.y()) * r.y + (dz.y() - o.y()) * r.z,
                    (dx.z() - o.z()) * r.x + (dy.z() - o.z()) * r.y + (dz.z() - o.z()) * r.z};
        };
        const auto sz = thing.form.size.metres();
        return {center, map_dir({1.0F, 0.0F, 0.0F}), map_dir({0.0F, 1.0F, 0.0F}),
                map_dir({0.0F, 0.0F, 1.0F}), {sz.x, sz.y, sz.z}};
    }
    [[nodiscard]] static std::optional<Grab> find_target(
        const Pinch& pinch, const std::optional<wire::Vec3>& hand_scene, const RoomPlacement& room,
        const Scene& scene, const ThingsMoment& things, std::span<const ShownThing> loose,
        const loose::ModelMeshBank* meshes, const ThingAnimBook& anims) {
        std::optional<Grab> best;
        float best_dist = 1.0e9F;
        if (hand_scene) {
            things.for_each([&](const land::CityPlace& city, const things::Thing& thing) {
                if (!thing.form.model) { return; }
                const auto ctrls = anims.controls(thing.id);
                const auto mesh = ctrls.empty() ? nullptr : meshes->peek(thing.form.model->file);
                if (!mesh) { return; }
                const auto pose = pose_of(city, thing, scene, loose);
                for (const auto& ctrl : ctrls) {
                    if (ctrl.part_id == 0U || ctrl.part_id > mesh->parts.size()) { continue; }
                    const auto& p = mesh->parts[ctrl.part_id - 1U].pivot;
                    const auto off = pose.local_to_scene({p.x * pose.size.x, p.y * pose.size.y, p.z * pose.size.z});
                    const float d = std::hypot(hand_scene->x() - (pose.center.x() + off.x),
                                               hand_scene->y() - (pose.center.y() + off.y),
                                               hand_scene->z() - (pose.center.z() + off.z));
                    if (d <= ctrl.reach && d < best_dist) {
                        best_dist = d;
                        best = Grab{.thing = thing.id, .part_id = ctrl.part_id,
                                    .part_name = std::string{mesh->part_name(ctrl.part_id)},
                                    .control = ctrl, .origin_scene = *hand_scene};
                    }
                }
            });
            if (best) { return best; }
        }
        if (pinch.ray) {
            if (const auto hit = ThingSight::nearest({*pinch.ray, room}, scene, things, kRayGrabMetres, loose, meshes)) {
                for (const auto& ctrl : anims.controls(hit->thing.thing.id)) {
                    if (ctrl.part_id == hit->part_id) {
                        const wire::Vec3 pt = hand_scene ? *hand_scene : Sightline{*pinch.ray, room}.at(hit->metres);
                        return Grab{.thing = hit->thing.thing.id, .part_id = ctrl.part_id,
                                    .part_name = hit->part_name, .control = ctrl,
                                    .origin_scene = pt, .ray_depth = hit->metres};
                    }
                }
            }
        }
        return std::nullopt;
    }
    static void apply_throw(const Grab& g, const physics::Real3& local, float& vx, float& vy, ThingAnimBook& anims) {
        const auto& c = g.control;
        float rx = 0.0F, ry = 0.0F, rz = 0.0F;
        if (c.mode == things::PartControlMode::Joystick) {
            vx = std::clamp(local.x / kJoystickThrowMetres, -1.0F, 1.0F);
            vy = std::clamp(-local.z / kJoystickThrowMetres, -1.0F, 1.0F);
            rz = (vx >= 0.0F ? vx * c.max_x : -vx * c.min_x);
            rx = (vy >= 0.0F ? vy * c.max_y : -vy * c.min_y);
        } else if (c.mode == things::PartControlMode::Lever) {
            vx = std::clamp(g.start_x + local.y / kLeverThrowMetres, 0.0F, 1.0F);
            rx = c.min_x + vx * (c.max_x - c.min_x);
        } else {
            vx = std::clamp(local.x / kDialThrowMetres, -1.0F, 1.0F);
            ry = 0.5F * (c.min_x + c.max_x) + 0.5F * vx * (c.max_x - c.min_x);
        }
        anims.set_local_override(g.thing, g.part_id, rx, ry, rz);
    }
    static void release(Grab& g, ThingAnimBook& anims, const SendFn& send) {
        const bool recenter = g.control.mode == things::PartControlMode::Joystick;
        anims.clear_local_override(g.thing, g.part_id);
        if (send) { send({g.thing, g.part_id, g.part_name, "control_end", recenter ? 0.0F : g.last_x, recenter ? 0.0F : g.last_y}); }
        g = {};
    }
    [[nodiscard]] static std::optional<Pinch> find_pinch(const HeldPinches& held, std::uint32_t num) {
        if (num == 0) { return std::nullopt; }
        if (held.walking && held.walking->number == num) { return held.walking; }
        return (held.other && held.other->number == num) ? held.other : std::nullopt;
    }
    [[nodiscard]] static std::optional<Pinch> find_hand_pinch(const HeldPinches& held, Hand hand, bool accept_unknown) {
        auto ok = [&](const std::optional<Pinch>& p) { return p && (p->hand == hand || (accept_unknown && p->hand == Hand::Unknown)); };
        return ok(held.other) ? held.other : (ok(held.walking) ? held.walking : std::nullopt);
    }

    std::array<Grab, 2> grabs_{};
};

}  // namespace vw::client
