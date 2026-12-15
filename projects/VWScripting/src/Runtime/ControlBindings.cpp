#include <VWScripting/Runtime/ControlBindings.hpp>

#include <VWScripting/Runtime/ScriptBindings.hpp>
#include <VWScripting/Runtime/ScriptInstance.hpp>

#include <lua.h>
#include <lualib.h>

#include <algorithm>
#include <cmath>

namespace vw::scripting {
namespace {

constexpr double kDegToRad = 3.14159265358979323846 / 180.0;
constexpr double kMaxJointDeg = 175.0;
constexpr double kMaxSliderMetres = 10.0;
constexpr double kMaxSpring = 1000.0;
constexpr double kMaxDamping = 200.0;
constexpr double kMaxRotorForce = 1'000'000.0;

bool is_finite_vec(const ScriptVec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

int l_set_interactable(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    lua_pushboolean(L, s->host().set_interactable &&
                           s->host().set_interactable(s->thing(), lua_toboolean(L, 2) != 0));
    return 1;
}
int l_is_interactable(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    lua_pushboolean(L, s->host().is_interactable && s->host().is_interactable(s->thing()));
    return 1;
}
int l_apply_local_force(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const ScriptVec3 f{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    lua_pushboolean(L, is_finite_vec(f) && s->host().apply_local_force &&
                           s->host().apply_local_force(s->thing(), f));
    return 1;
}
int l_apply_torque(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const ScriptVec3 t{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    lua_pushboolean(L, is_finite_vec(t) && s->host().apply_torque &&
                           s->host().apply_torque(s->thing(), t));
    return 1;
}
int l_apply_local_torque(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const ScriptVec3 t{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    lua_pushboolean(L, is_finite_vec(t) && s->host().apply_local_torque &&
                           s->host().apply_local_torque(s->thing(), t));
    return 1;
}
int l_angular_velocity(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto w =
        s->host().get_angular_velocity ? s->host().get_angular_velocity(s->thing()) : ScriptVec3{};
    lua_pushnumber(L, w.x); lua_pushnumber(L, w.y); lua_pushnumber(L, w.z);
    return 3;
}
int l_set_angular_velocity(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const ScriptVec3 w{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    lua_pushboolean(L, is_finite_vec(w) && s->host().set_angular_velocity &&
                           s->host().set_angular_velocity(s->thing(), w));
    return 1;
}

int l_set_hinge(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const double min_deg = luaL_checknumber(L, 2);
    const double max_deg = luaL_checknumber(L, 3);
    const double spring = luaL_optnumber(L, 4, 0.0);
    const double damping = luaL_optnumber(L, 5, 10.0);
    if (!std::isfinite(min_deg) || !std::isfinite(max_deg) || !std::isfinite(spring) ||
        !std::isfinite(damping) || spring < 0.0 || damping < 0.0 || !s->host().set_joint) {
        lua_pushboolean(L, false);
        return 1;
    }
    const double lo = std::clamp(std::min(min_deg, max_deg), -kMaxJointDeg, kMaxJointDeg);
    const double hi = std::clamp(std::max(min_deg, max_deg), -kMaxJointDeg, kMaxJointDeg);
    physics::JointLimits limits;
    limits.kind = physics::JointKind::Hinge;
    limits.min_a = static_cast<float>(lo * kDegToRad);
    limits.max_a = static_cast<float>(hi * kDegToRad);
    limits.rest_a = std::clamp(0.0F, limits.min_a, limits.max_a);
    limits.return_spring = static_cast<float>(std::min(spring, kMaxSpring));
    limits.damping = static_cast<float>(std::min(damping, kMaxDamping));
    lua_pushboolean(L, s->host().set_joint(s->thing(), limits));
    return 1;
}

int l_set_gimbal(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const double max_pitch_deg = luaL_checknumber(L, 2);
    const double max_roll_deg = luaL_checknumber(L, 3);
    const double spring = luaL_optnumber(L, 4, 40.0);
    const double damping = luaL_optnumber(L, 5, 12.0);
    if (!std::isfinite(max_pitch_deg) || !std::isfinite(max_roll_deg) || !std::isfinite(spring) ||
        !std::isfinite(damping) || max_pitch_deg <= 0.0 || max_roll_deg <= 0.0 || spring < 0.0 ||
        damping < 0.0 || !s->host().set_joint) {
        lua_pushboolean(L, false);
        return 1;
    }
    const float pitch_rad = static_cast<float>(std::min(max_pitch_deg, 85.0) * kDegToRad);
    const float roll_rad = static_cast<float>(std::min(max_roll_deg, 85.0) * kDegToRad);
    physics::JointLimits limits;
    limits.kind = physics::JointKind::Gimbal;
    limits.min_a = -pitch_rad;
    limits.max_a = pitch_rad;
    limits.min_b = -roll_rad;
    limits.max_b = roll_rad;
    limits.rest_a = 0.0F;
    limits.rest_b = 0.0F;
    limits.return_spring = static_cast<float>(std::min(spring, kMaxSpring));
    limits.damping = static_cast<float>(std::min(damping, kMaxDamping));
    limits.circular_limit = true;
    lua_pushboolean(L, s->host().set_joint(s->thing(), limits));
    return 1;
}

int l_set_slider(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const double min_m = luaL_checknumber(L, 2);
    const double max_m = luaL_checknumber(L, 3);
    const double spring = luaL_optnumber(L, 4, 0.0);
    const double damping = luaL_optnumber(L, 5, 10.0);
    if (!std::isfinite(min_m) || !std::isfinite(max_m) || !std::isfinite(spring) ||
        !std::isfinite(damping) || spring < 0.0 || damping < 0.0 || !s->host().set_joint) {
        lua_pushboolean(L, false);
        return 1;
    }
    const double lo = std::clamp(std::min(min_m, max_m), -kMaxSliderMetres, kMaxSliderMetres);
    const double hi = std::clamp(std::max(min_m, max_m), -kMaxSliderMetres, kMaxSliderMetres);
    physics::JointLimits limits;
    limits.kind = physics::JointKind::Slider;
    limits.min_a = static_cast<float>(lo);
    limits.max_a = static_cast<float>(hi);
    limits.rest_a = std::clamp(0.0F, limits.min_a, limits.max_a);
    limits.return_spring = static_cast<float>(std::min(spring, kMaxSpring));
    limits.damping = static_cast<float>(std::min(damping, kMaxDamping));
    lua_pushboolean(L, s->host().set_joint(s->thing(), limits));
    return 1;
}

int l_clear_joint(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    if (s->host().clear_joint) s->host().clear_joint(s->thing());
    return 0;
}

int l_joint_a(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    lua_pushnumber(L, s->host().get_joint ? s->host().get_joint(s->thing()).a : 0.0);
    return 1;
}

int l_joint_b(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    lua_pushnumber(L, s->host().get_joint ? s->host().get_joint(s->thing()).b : 0.0);
    return 1;
}

int l_joint_unit_a(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    lua_pushnumber(L, s->host().get_joint ? s->host().get_joint(s->thing()).unit_a : 0.0);
    return 1;
}

int l_joint_unit_b(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    lua_pushnumber(L, s->host().get_joint ? s->host().get_joint(s->thing()).unit_b : 0.0);
    return 1;
}

int l_set_rotorcraft(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const double thrust = luaL_checknumber(L, 2);
    const double pitch = luaL_checknumber(L, 3);
    const double roll = luaL_checknumber(L, 4);
    const double yaw = luaL_checknumber(L, 5);
    if (!std::isfinite(thrust) || !std::isfinite(pitch) || !std::isfinite(roll) ||
        !std::isfinite(yaw) || thrust < 0.0 || pitch < 0.0 || roll < 0.0 || yaw < 0.0 ||
        !s->host().set_rotorcraft) {
        lua_pushboolean(L, false);
        return 1;
    }
    auto make = physics::RotorMake::light_helicopter();
    const float scale = static_cast<float>(std::min(thrust, kMaxRotorForce) / 18'000.0);
    make.max_thrust = static_cast<float>(std::min(thrust, kMaxRotorForce));
    make.pitch_torque = static_cast<float>(std::min(pitch, kMaxRotorForce));
    make.roll_torque = static_cast<float>(std::min(roll, kMaxRotorForce));
    make.yaw_torque = static_cast<float>(std::min(yaw, kMaxRotorForce));
    make.linear_drag *= scale;
    make.quadratic_drag *= scale;
    make.angular_damping *= scale;
    make.auto_level *= scale;
    lua_pushboolean(L, s->host().set_rotorcraft(s->thing(), make));
    return 1;
}

int l_set_rotor_controls(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const double collective = luaL_checknumber(L, 2);
    const double pitch = luaL_checknumber(L, 3);
    const double roll = luaL_checknumber(L, 4);
    const double yaw = luaL_checknumber(L, 5);
    if (!std::isfinite(collective) || !std::isfinite(pitch) || !std::isfinite(roll) ||
        !std::isfinite(yaw) || !s->host().set_rotor_controls) {
        lua_pushboolean(L, false);
        return 1;
    }
    const physics::RotorControls ctrl{
        .collective = static_cast<float>(std::clamp(collective, 0.0, 1.0)),
        .pitch = static_cast<float>(std::clamp(pitch, -1.0, 1.0)),
        .roll = static_cast<float>(std::clamp(roll, -1.0, 1.0)),
        .yaw = static_cast<float>(std::clamp(yaw, -1.0, 1.0)),
    };
    lua_pushboolean(L, s->host().set_rotor_controls(s->thing(), ctrl));
    return 1;
}

constexpr luaL_Reg kControlMethods[] = {
    {"setInteractable", l_set_interactable}, {"isInteractable", l_is_interactable},
    {"applyLocalForce", l_apply_local_force}, {"applyTorque", l_apply_torque},
    {"applyLocalTorque", l_apply_local_torque}, {"angularVelocity", l_angular_velocity},
    {"setAngularVelocity", l_set_angular_velocity}, {"setHinge", l_set_hinge},
    {"setGimbal", l_set_gimbal}, {"setSlider", l_set_slider}, {"clearJoint", l_clear_joint},
    {"jointA", l_joint_a}, {"jointB", l_joint_b}, {"jointUnitA", l_joint_unit_a},
    {"jointUnitB", l_joint_unit_b}, {"setRotorcraft", l_set_rotorcraft},
    {"setRotorControls", l_set_rotor_controls}, {nullptr, nullptr},
};

}  // namespace

void ControlBindings::register_methods(lua_State* L) {
    luaL_register(L, nullptr, kControlMethods);
}

}  // namespace vw::scripting
