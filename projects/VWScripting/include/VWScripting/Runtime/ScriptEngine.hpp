#pragma once

#include <VWScripting/Core/BytecodeCache.hpp>
#include <VWScripting/Core/ScriptHost.hpp>
#include <VWScripting/Core/ScriptTypes.hpp>
#include <VWScripting/Runtime/ScriptInstance.hpp>

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace vw::scripting {

/// Server-side Luau scripting engine managing all scripted objects in a world, shared bytecode
/// compilation, owner-scoped object messaging, wear attachments, and per-tick scheduling.
class ScriptEngine {
public:
    explicit ScriptEngine(ScriptHost host, ScriptLimits limits = {});

    /// Compiles and attaches a script to `thing`, unloading any previous script on it first.
    [[nodiscard]] std::optional<ScriptError> load(ThingId thing, PersonId owner,
                                                  std::string_view source,
                                                  bool is_new_spawn = false);
    /// Calls `onUnload()` and removes the script on `thing`.
    void unload(ThingId thing);

    /// Advances world time, delivers queued owner-scoped messages, and steps all active scripts.
    void step(double dt);

    /// Records that `player` attached/wore `thing` on their avatar or HUD and fires `onAttach`.
    void attach(ThingId thing, PlayerId player, std::string_view point, bool is_hud);
    /// Clears wear attachment on `thing` and fires `onDetach`.
    void detach(ThingId thing, PlayerId player);

    /// Delivers a physics collision event between two objects (when either is scripted).
    void notify_collision(ThingId a, ThingId b, double impact_speed);
    /// Delivers a constrained hand-control joint change event (`a`, `b` in [-1, 1]).
    void notify_joint_changed(ThingId thing, double a, double b);
    /// Delivers a player click on `thing`, targeting a named vertex group/part (`part_id`/`part_name`).
    void dispatch_click(ThingId thing, PlayerId player, std::uint32_t part_id,
                        std::string_view part_name);
    /// Delivers a script interaction menu selection on `thing`.
    void dispatch_menu_action(ThingId thing, PlayerId player, std::string_view action_id);
    /// Delivers a live physical hand-control input (`x`, `y` normalized) on a named part.
    void dispatch_control(ThingId thing, PlayerId player, std::uint32_t part_id,
                          std::string_view part_name, double x, double y, bool active);
    /// Delivers seat sit/stand lifecycle notifications to `thing`.
    void dispatch_sit(ThingId thing, PlayerId player, std::string_view seat_id);
    void dispatch_stand(ThingId thing, PlayerId player, std::string_view seat_id);

    [[nodiscard]] ScriptInstance* find(ThingId thing);
    [[nodiscard]] const ScriptInstance* find(ThingId thing) const;
    [[nodiscard]] std::size_t script_count() const { return scripts_.size(); }
    [[nodiscard]] std::size_t cached_bytecode_count() const { return cache_.size(); }
    [[nodiscard]] double world_time() const { return world_time_; }

private:
    void enqueue_message(ScriptMessage message);
    void flush_messages();

    ScriptHost host_;
    ScriptLimits limits_;
    BytecodeCache cache_;
    double world_time_ = 0.0;
    std::map<ThingId, std::unique_ptr<ScriptInstance>> scripts_;
    std::vector<ScriptMessage> pending_messages_;
};

}  // namespace vw::scripting
