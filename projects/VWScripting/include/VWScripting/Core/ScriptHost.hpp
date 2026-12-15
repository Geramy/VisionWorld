#pragma once

#include <VWScripting/Core/ScriptTypes.hpp>
#include <VWShared/Things/ThingAnim.hpp>

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace vw::scripting {

/// Host callbacks connecting the Luau scripting runtime to the world server and physics engine.
/// Every player-control callback is gated by the runtime: scripts may ONLY control a player who
/// is currently wearing the scripted object on their avatar or HUD.
struct ScriptHost {
    // Object presentation & basic actions (from docs/scripting/ScriptGuide.md)
    std::function<void(ThingId, ScriptVec3, double)> move_to;
    std::function<void(ThingId, double, double)> turn_to;
    std::function<void(ThingId, double)> spin;
    std::function<void(ThingId, bool)> set_open;
    std::function<void(ThingId, double, double, double)> set_color;
    std::function<void(ThingId, bool)> set_light;
    std::function<void(ThingId, const std::string&)> set_text;
    std::function<void(ThingId, const std::string&)> play_sound;
    std::function<void(ThingId, const std::string&)> add_option;
    std::function<void(ThingId, double)> set_near;
    std::function<bool(ThingId, PlayerId, const std::string&)> give;
    std::function<bool(ThingId, PlayerId, const std::string&, bool)> attach_to;
    std::function<void(ThingId)> detach;
    std::function<void(ThingId, const std::string&, const ScriptValue&)> save_value;
    std::function<std::optional<ScriptValue>(ThingId, const std::string&)> load_value;

    // Physics controls on the object itself
    std::function<bool(ThingId, things::Hold)> set_hold;
    std::function<things::Hold(ThingId)> get_hold;
    std::function<bool(ThingId, bool)> set_interactable;
    std::function<bool(ThingId)> is_interactable;
    std::function<ScriptVec3(ThingId)> get_position;
    std::function<ScriptVec3(ThingId)> get_velocity;
    std::function<bool(ThingId, ScriptVec3)> set_velocity;
    std::function<ScriptVec3(ThingId)> get_angular_velocity;
    std::function<bool(ThingId, ScriptVec3)> set_angular_velocity;
    std::function<bool(ThingId, ScriptVec3)> apply_impulse;
    std::function<bool(ThingId, ScriptVec3)> apply_force;
    std::function<bool(ThingId, ScriptVec3)> apply_local_force;
    std::function<bool(ThingId, ScriptVec3)> apply_torque;
    std::function<bool(ThingId, ScriptVec3)> apply_local_torque;

    // Scriptable constrained hand-control joints & rotorcraft flight
    std::function<bool(ThingId, const physics::JointLimits&)> set_joint;
    std::function<void(ThingId)> clear_joint;
    std::function<ScriptJointReading(ThingId)> get_joint;
    std::function<bool(ThingId, const physics::RotorMake&)> set_rotorcraft;
    std::function<bool(ThingId, const physics::RotorControls&)> set_rotor_controls;

    // Named mesh parts (vertex groups) & attached GLB animations
    std::function<bool(ThingId, const std::string&, bool, double)> play_animation;
    std::function<void(ThingId, const std::string&)> stop_animation;
    std::function<bool(ThingId, std::uint32_t, const std::string&, ScriptVec3, ScriptVec3)> set_part_transform;
    std::function<bool(ThingId, std::uint32_t, const std::string&, bool)> set_part_solid;
    std::function<std::vector<ScriptPartInfo>(ThingId)> get_parts;
    std::function<std::vector<ScriptAnimInfo>(ThingId)> get_animations;

    // Script-defined quick-tap interaction menus, seats, and physical hand controls
    std::function<void(ThingId, const std::vector<things::ThingMenuOption>&)> set_menu;
    std::function<bool(ThingId, const things::ThingMenuOption&)> add_menu_option;
    std::function<bool(ThingId, const things::ThingSeat&)> add_seat;
    std::function<void(ThingId)> clear_seats;
    std::function<std::optional<std::string>(ThingId, PlayerId, const std::string&)> sit_player;
    std::function<bool(ThingId, PlayerId)> stand_player;
    std::function<std::vector<things::ThingSeat>(ThingId)> get_seats;
    std::function<bool(ThingId, const std::string&, const things::PartControl&)> add_control;
    std::function<void(ThingId)> clear_controls;

    // Player queries (safe, read-only)
    std::function<std::optional<PlayerInfo>(PlayerId)> find_player;
    std::function<std::vector<PlayerInfo>(ThingId, double)> players_near;
    std::function<bool(PersonId, PersonId)> is_friend;

    // Player controls (ONLY invoked by runtime when player is wearing this object on avatar or HUD)
    std::function<bool(PlayerId, ScriptVec3)> player_apply_impulse;
    std::function<bool(PlayerId, ScriptVec3)> player_set_velocity;
    std::function<bool(PlayerId, ScriptVec3)> player_move_to;
    std::function<bool(PlayerId, double)> player_set_gravity_scale;
    std::function<bool(PlayerId, const std::string&, const std::string&, const std::string&)> show_hud;
    std::function<void(PlayerId, const std::string&)> hide_hud;
};

}  // namespace vw::scripting
