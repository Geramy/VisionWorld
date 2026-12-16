#pragma once

#include <VWScripting/Core/BytecodeCache.hpp>
#include <VWScripting/Core/ScriptHost.hpp>
#include <VWScripting/Core/ScriptTypes.hpp>
#include <VWScripting/Sandbox/ScriptSandbox.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

struct lua_State;

namespace vw::scripting {

/// One running Luau script attached to a single object (`ThingId`). Manages its sandbox,
/// cooperative `wait`/`after`/`start` scheduler, owner-only console, and wear attachment state.
class ScriptInstance {
public:
    using SendCallback = std::function<void(ScriptMessage)>;

    ScriptInstance(ThingId thing, PersonId owner, ScriptHost& host, SendCallback on_send,
                   const double& world_time, ScriptLimits limits = {});
    ~ScriptInstance();

    ScriptInstance(const ScriptInstance&) = delete;
    ScriptInstance& operator=(const ScriptInstance&) = delete;

    /// Loads compiled bytecode and executes its top-level chunk.
    [[nodiscard]] std::optional<ScriptError> load(const BytecodeCache::Compiled& compiled);

    /// Advances waiting coroutines, scheduled timers, and calls `loop(dt)` if defined.
    void step(double dt);

    // Event dispatchers (all fail safely into `errors()` without stopping other events).
    void on_spawn();
    void on_load(double slept_seconds);
    void on_unload();
    void on_touch(PlayerId player);
    void on_click(PlayerId player, std::string_view part_name, std::uint32_t part_id);
    void on_player_near(PlayerId player);
    void on_player_far(PlayerId player);
    void on_sit(PlayerId player, std::string_view seat_id = {});
    void on_stand(PlayerId player, std::string_view seat_id = {});
    void on_menu_option(PlayerId player, std::string_view option_name);
    void on_control(PlayerId player, std::string_view part_name, std::uint32_t part_id,
                    double x, double y, bool active);
    void on_message(std::string_view name, const ScriptValue& value);
    void on_attach(PlayerId player, std::string_view point, bool is_hud);
    void on_detach(PlayerId player);
    void on_collide(ThingId other, double impact_speed);
    void on_joint_changed(double a, double b);
    [[nodiscard]] bool can_use(PlayerId player);

    /// Sets or clears which player currently wears this scripted object (avatar or HUD).
    void set_attachment(std::optional<WearAttachment> attachment) { attachment_ = std::move(attachment); }
    [[nodiscard]] const std::optional<WearAttachment>& attachment() const { return attachment_; }
    /// Security gate: true ONLY when `player` is currently wearing this object on avatar or HUD.
    [[nodiscard]] bool is_worn_by(PlayerId player) const {
        return attachment_.has_value() && attachment_->player == player;
    }

    // Internal runtime helpers used by ScriptBindings.
    [[nodiscard]] lua_State* state() const { return sandbox_.state(); }
    [[nodiscard]] ThingId thing() const { return thing_; }
    [[nodiscard]] PersonId owner() const { return owner_; }
    [[nodiscard]] ScriptHost& host() { return host_; }
    [[nodiscard]] double now() const { return world_time_; }
    void emit_send(std::string name, ScriptValue value);
    void log_print(std::string text);
    void record_error(std::string message);
    void request_wait(double seconds) { pending_wait_ = seconds < 0.0 ? 0.0 : seconds; }
    [[nodiscard]] std::uint64_t schedule_timer(double seconds, int fn_ref);
    void cancel_timer(std::uint64_t id);
    bool spawn_thread(int fn_ref);
    void register_part_click(std::string part_name, std::uint32_t part_id, int fn_ref);
    void register_menu_action(int fn_ref);
    void register_part_control(std::string part_name, std::uint32_t part_id, int fn_ref);

    [[nodiscard]] const std::vector<std::string>& console() const { return console_; }
    [[nodiscard]] const std::vector<ScriptError>& errors() const { return errors_; }
    [[nodiscard]] std::size_t memory_used() const { return sandbox_.memory_used(); }
    [[nodiscard]] bool is_loaded() const { return loaded_; }

private:
    struct WaitingThread {
        int ref = 0;
        lua_State* thread = nullptr;
        double wake_at = 0.0;
    };
    struct TimerEntry {
        std::uint64_t id = 0;
        int fn_ref = 0;
        double fire_at = 0.0;
        bool cancelled = false;
    };
    struct PartClickHandler {
        std::string part_name;
        std::uint32_t part_id = 0;
        int fn_ref = 0;
    };

    void resume_thread(lua_State* thread, int thread_ref, int nargs);
    void call_ref(int fn_ref, const std::function<int(lua_State*)>& push_args);
    void dispatch(std::string_view event_name, const std::function<int(lua_State*)>& push_args);
    void release_refs();

    ThingId thing_{};
    PersonId owner_{};
    ScriptHost& host_;
    SendCallback on_send_;
    const double& world_time_;
    ScriptSandbox sandbox_;
    std::optional<WearAttachment> attachment_;
    std::vector<WaitingThread> waiting_;
    std::vector<TimerEntry> timers_;
    std::vector<PartClickHandler> part_clicks_;
    std::vector<int> menu_actions_;
    std::vector<PartClickHandler> part_controls_;
    std::uint64_t next_timer_id_ = 1;
    double pending_wait_ = 0.0;
    bool loaded_ = false;
    std::vector<std::string> console_;
    std::vector<ScriptError> errors_;
};

}  // namespace vw::scripting
