#pragma once

#include <VWPhysics/Flight/Rotorcraft.hpp>
#include <VWPhysics/Joints/JointControl.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Things/Thing.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>

namespace vw::scripting {

/// Scalar value scripts can save, send in messages, or pass across the boundary.
using ScriptValue = std::variant<bool, double, std::string>;

/// 3D vector in local/world metres or metres per second.
struct ScriptVec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    [[nodiscard]] bool operator==(const ScriptVec3&) const = default;
};

/// Resource limits enforced per script instance so no single script can stall the server.
struct ScriptLimits {
    std::size_t max_memory_bytes = 2 * 1024 * 1024;
    std::uint32_t max_interrupt_steps = 50'000;
    std::size_t max_threads = 16;
    std::size_t max_timers = 32;
    std::size_t max_console_lines = 64;
};

/// Diagnostic produced on compile or runtime failure.
struct ScriptError {
    int line = 0;
    std::string message;
};

/// Identifies a player currently wearing this scripted object on their avatar or HUD.
struct WearAttachment {
    PlayerId player{};
    std::string point;
    bool is_hud = false;
};

/// Snapshot of a player visible to a script.
struct PlayerInfo {
    PlayerId id{};
    std::string stable_id;
    std::string name;
    PersonId person{};
    ScriptVec3 position{};
};

/// Message sent between objects owned by the same person.
struct ScriptMessage {
    ThingId sender{};
    PersonId owner{};
    std::string name;
    ScriptValue value;
};

/// Normalized and unit readings from a constrained hand-control joint.
struct ScriptJointReading {
    double a = 0.0;
    double b = 0.0;
    double unit_a = 0.0;
    double unit_b = 0.0;
};

/// Named mesh vertex group / part metadata exposed to Luau scripts.
struct ScriptPartInfo {
    std::uint32_t id = 0;
    std::string name;
};

/// Attached GLB animation clip metadata exposed to Luau scripts.
struct ScriptAnimInfo {
    std::string name;
    double duration = 0.0;
};

}  // namespace vw::scripting
