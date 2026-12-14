#pragma once

#include <VWLoose/Things/LooseCatalogue.hpp>
#include <VWPhysics/Flight/Rotorcraft.hpp>
#include <VWPhysics/Joints/JointControl.hpp>
#include <VWScripting/Core/ScriptHost.hpp>
#include <VWScripting/Runtime/ScriptEngine.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

#include <cmath>
#include <cstdint>
#include <optional>
#include <unordered_map>

namespace vw::server {

/// Bridges server-side Luau scripts with constrained hand-control joints, local force/torque
/// physics, interactable flags, and rotorcraft (helicopter) flight in LooseWorld.
class ScriptPhysics {
public:
    static constexpr std::uint64_t kMaxBodyId = 0xFFFF'FFFEULL;

    [[nodiscard]] static std::optional<physics::BodyId> body_of(ThingId id) {
        const auto raw = static_cast<std::uint64_t>(id);
        return (raw > 0 && raw <= kMaxBodyId)
                   ? std::optional{physics::BodyId{static_cast<std::uint32_t>(raw)}}
                   : std::nullopt;
    }

    /// Mounts a joint control onto a parent body (e.g. a cockpit cyclic/collective on a helicopter).
    template <typename World>
    void attach_joint_to_parent(World& world, ThingId joint_thing, ThingId parent_thing) {
        if (auto it = joints_.find(joint_thing); it != joints_.end()) {
            it->second.parent = parent_thing;
            if (const auto jb = body_of(joint_thing), pb = body_of(parent_thing); jb && pb) {
                world.excuse_touch(*jb, *pb);
            }
        }
    }

    void forget(ThingId id) {
        joints_.erase(id);
        rotors_.erase(id);
    }

    template <typename World>
    void bind_host(scripting::ScriptHost& host, World& world) {
        host.set_interactable = [&world](ThingId id, bool on) {
            const auto body = body_of(id);
            if (!body) return false;
            world.set_interactable(*body, on);
            return true;
        };
        host.is_interactable = [&world](ThingId id) {
            const auto body = body_of(id);
            return body && world.is_interactable(*body);
        };
        host.apply_local_force = [&world](ThingId id, scripting::ScriptVec3 f) {
            constexpr float dt = 1.0F / 30.0F;
            const auto body = body_of(id);
            const auto view = body ? world.look_at(*body) : std::nullopt;
            if (!view) return false;
            const physics::Real3 local{static_cast<float>(f.x), static_cast<float>(f.y),
                                       static_cast<float>(f.z)};
            world.push(*body, view->turn.apply(local) * dt);
            return true;
        };
        host.apply_torque = [&world](ThingId id, scripting::ScriptVec3 t) {
            constexpr float dt = 1.0F / 30.0F;
            const auto body = body_of(id);
            const auto view = body ? world.look_at(*body) : std::nullopt;
            if (!view) return false;
            const auto w = globe::LocalFrame::facing_north(view->place).turn_to({t.x, t.y, t.z});
            world.twist(*body,
                        {static_cast<float>(w.x) * dt, static_cast<float>(w.y) * dt,
                         static_cast<float>(w.z) * dt});
            return true;
        };
        host.apply_local_torque = [&world](ThingId id, scripting::ScriptVec3 t) {
            constexpr float dt = 1.0F / 30.0F;
            const auto body = body_of(id);
            const auto view = body ? world.look_at(*body) : std::nullopt;
            if (!view) return false;
            const physics::Real3 local{static_cast<float>(t.x), static_cast<float>(t.y),
                                       static_cast<float>(t.z)};
            world.twist(*body, view->turn.apply(local) * dt);
            return true;
        };
        host.get_angular_velocity = [&world](ThingId id) -> scripting::ScriptVec3 {
            const auto body = body_of(id);
            const auto view = body ? world.look_at(*body) : std::nullopt;
            if (!view) return {};
            const auto l = globe::LocalFrame::facing_north(view->place)
                               .turn_from({view->spin.x, view->spin.y, view->spin.z});
            return {l.x, l.y, l.z};
        };
        host.set_angular_velocity = [&world](ThingId id, scripting::ScriptVec3 w) {
            const auto body = body_of(id);
            auto view = body ? world.look_at(*body) : std::nullopt;
            if (!view) return false;
            const auto v = globe::LocalFrame::facing_north(view->place).turn_to({w.x, w.y, w.z});
            view->spin = {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
            world.correct(*view);
            return true;
        };
        host.set_joint = [this, &world](ThingId id, const physics::JointLimits& limits) {
            const auto body = body_of(id);
            if (!body) return false;
            physics::Stand base{globe::Place::above({0.0, 1.0, 0.0}, 1.0), physics::Turn{}};
            if (const auto view = world.look_at(*body)) {
                base = {view->place, view->turn};
            }
            auto& entry = joints_[id];
            entry.control = physics::JointControl{limits};
            entry.base_stand = base;
            entry.last_a = entry.control.normalized_a();
            entry.last_b = entry.control.normalized_b();
            world.set_interactable(*body, true);
            return true;
        };
        host.clear_joint = [this](ThingId id) { joints_.erase(id); };
        host.get_joint = [this](ThingId id) -> scripting::ScriptJointReading {
            const auto it = joints_.find(id);
            if (it == joints_.end()) return {};
            const auto& c = it->second.control;
            return {.a = c.normalized_a(), .b = c.normalized_b(),
                    .unit_a = c.unit_a(), .unit_b = c.unit_b()};
        };
        host.set_rotorcraft = [this, &world](ThingId id, const physics::RotorMake& make) {
            const auto body = body_of(id);
            if (!body || !world.look_at(*body)) return false;
            rotors_[id].make = make;
            return true;
        };
        host.set_rotor_controls = [this](ThingId id, const physics::RotorControls& controls) {
            auto it = rotors_.find(id);
            if (it == rotors_.end()) return false;
            it->second.controls = controls;
            return true;
        };
    }

    /// Drives a constrained hand control with an explicit hand position (or test driver).
    template <typename World>
    bool move_joint_hand(World& world, scripting::ScriptEngine& engine, ThingId id,
                         const globe::Place& hand_place, double dt) {
        const float fdt = static_cast<float>(dt);
        auto it = joints_.find(id);
        if (it == joints_.end() || !std::isfinite(fdt) || fdt <= 0.0F) return false;
        const auto parent_stand = resolve_parent_stand(world, it->second);
        it->second.control.step_hand(parent_stand, hand_place, fdt);
        apply_joint_result(world, engine, id, it->second, parent_stand);
        return true;
    }

    /// Steps all active constrained joints (reading held hands from LooseWorld) and applies
    /// rotorcraft aerodynamics for one server tick.
    template <typename World>
    void step(World& world, scripting::ScriptEngine& engine, double dt) {
        const float fdt = static_cast<float>(dt);
        if (!std::isfinite(fdt) || fdt <= 0.0F) return;
        const float clamped_dt = std::min(fdt, 0.1F);
        for (auto& [id, entry] : joints_) {
            const auto parent_stand = resolve_parent_stand(world, entry);
            const auto body = body_of(id);
            if (const auto* hold = body ? world.hold_of(*body) : nullptr) {
                entry.control.step_hand(parent_stand, hold->wish.place, clamped_dt);
            } else {
                entry.control.step_free(clamped_dt);
            }
            apply_joint_result(world, engine, id, entry, parent_stand);
        }
        for (const auto& [id, rotor] : rotors_) {
            const auto body = body_of(id);
            const auto view = body ? world.look_at(*body) : std::nullopt;
            if (!view) continue;
            const auto up = physics::Real3::from(view->place.up());
            const auto push = physics::Rotorcraft(*view, rotor.make, rotor.controls, up).push();
            world.push(*body, push.force * clamped_dt);
            world.twist(*body, push.torque * clamped_dt);
        }
    }

private:
    struct JointEntry {
        physics::JointControl control;
        physics::Stand base_stand;
        std::optional<ThingId> parent;
        float last_a = 0.0F;
        float last_b = 0.0F;
    };
    struct RotorEntry {
        physics::RotorMake make = physics::RotorMake::light_helicopter();
        physics::RotorControls controls{};
    };

    template <typename World>
    [[nodiscard]] physics::Stand resolve_parent_stand(const World& world,
                                                      const JointEntry& entry) const {
        if (entry.parent) {
            if (const auto pbody = body_of(*entry.parent)) {
                if (const auto pview = world.look_at(*pbody)) {
                    return {pview->place, pview->turn};
                }
            }
        }
        return entry.base_stand;
    }

    template <typename World>
    void apply_joint_result(World& world, scripting::ScriptEngine& engine, ThingId id,
                            JointEntry& entry, const physics::Stand& parent_stand) {
        if (const auto body = body_of(id)) {
            if (auto view = world.look_at(*body)) {
                const auto grip = entry.control.handle_stand(parent_stand);
                view->place = grip.place;
                view->turn = grip.turn;
                view->speed = {};
                view->spin = {};
                world.correct(*view);
            }
        }
        const float na = entry.control.normalized_a();
        const float nb = entry.control.normalized_b();
        if (std::fabs(na - entry.last_a) > 1e-4F || std::fabs(nb - entry.last_b) > 1e-4F) {
            entry.last_a = na;
            entry.last_b = nb;
            engine.notify_joint_changed(id, na, nb);
        }
    }

    std::unordered_map<ThingId, JointEntry> joints_;
    std::unordered_map<ThingId, RotorEntry> rotors_;
};

}  // namespace vw::server
