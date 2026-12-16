#include <VWScripting/Runtime/ScriptEngine.hpp>

#include <utility>

namespace vw::scripting {

ScriptEngine::ScriptEngine(ScriptHost host, ScriptLimits limits)
    : host_(std::move(host)), limits_(limits) {}

std::optional<ScriptError> ScriptEngine::load(ThingId thing, PersonId owner,
                                              std::string_view source, bool is_new_spawn) {
    const auto compiled = cache_.compile(source);
    if (const auto* err = std::get_if<ScriptError>(&compiled)) {
        return *err;
    }
    unload(thing);
    auto instance = std::make_unique<ScriptInstance>(
        thing, owner, host_, [this](ScriptMessage msg) { enqueue_message(std::move(msg)); },
        world_time_, limits_);
    if (const auto err = instance->load(*std::get<std::shared_ptr<const BytecodeCache::Compiled>>(compiled))) {
        return err;
    }
    auto* ptr = instance.get();
    scripts_.emplace(thing, std::move(instance));
    if (is_new_spawn) {
        ptr->on_spawn();
    }
    ptr->on_load(0.0);
    flush_messages();
    return std::nullopt;
}

void ScriptEngine::unload(ThingId thing) {
    const auto it = scripts_.find(thing);
    if (it == scripts_.end()) {
        return;
    }
    it->second->on_unload();
    scripts_.erase(it);
}

void ScriptEngine::step(double dt) {
    if (dt > 0.0) {
        world_time_ += dt;
    }
    flush_messages();
    std::vector<ThingId> ids;
    ids.reserve(scripts_.size());
    for (const auto& [id, _] : scripts_) {
        ids.push_back(id);
    }
    for (const auto id : ids) {
        if (auto* script = find(id)) {
            script->step(dt);
        }
    }
    flush_messages();
}

void ScriptEngine::attach(ThingId thing, PlayerId player, std::string_view point, bool is_hud) {
    if (auto* script = find(thing)) {
        script->on_attach(player, point, is_hud);
        flush_messages();
    }
}

void ScriptEngine::detach(ThingId thing, PlayerId player) {
    if (auto* script = find(thing)) {
        script->on_detach(player);
        flush_messages();
    }
}

void ScriptEngine::notify_collision(ThingId a, ThingId b, double impact_speed) {
    if (auto* sa = find(a)) {
        sa->on_collide(b, impact_speed);
    }
    if (auto* sb = find(b)) {
        sb->on_collide(a, impact_speed);
    }
    flush_messages();
}

void ScriptEngine::notify_joint_changed(ThingId thing, double a, double b) {
    if (auto* script = find(thing)) {
        script->on_joint_changed(a, b);
        flush_messages();
    }
}

void ScriptEngine::dispatch_click(ThingId thing, PlayerId player, std::uint32_t part_id,
                                  std::string_view part_name) {
    if (auto* script = find(thing)) {
        script->on_click(player, part_name, part_id);
        flush_messages();
    }
}

void ScriptEngine::dispatch_menu_action(ThingId thing, PlayerId player, std::string_view action_id) {
    if (auto* script = find(thing)) {
        script->on_menu_option(player, action_id);
        flush_messages();
    }
}

void ScriptEngine::dispatch_control(ThingId thing, PlayerId player, std::uint32_t part_id,
                                    std::string_view part_name, double x, double y, bool active) {
    if (auto* script = find(thing)) {
        script->on_control(player, part_name, part_id, x, y, active);
        flush_messages();
    }
}

void ScriptEngine::dispatch_sit(ThingId thing, PlayerId player, std::string_view seat_id) {
    if (auto* script = find(thing)) {
        script->on_sit(player, seat_id);
        flush_messages();
    }
}

void ScriptEngine::dispatch_stand(ThingId thing, PlayerId player, std::string_view seat_id) {
    if (auto* script = find(thing)) {
        script->on_stand(player, seat_id);
        flush_messages();
    }
}

ScriptInstance* ScriptEngine::find(ThingId thing) {
    const auto it = scripts_.find(thing);
    return it != scripts_.end() ? it->second.get() : nullptr;
}

const ScriptInstance* ScriptEngine::find(ThingId thing) const {
    const auto it = scripts_.find(thing);
    return it != scripts_.end() ? it->second.get() : nullptr;
}

void ScriptEngine::enqueue_message(ScriptMessage message) {
    pending_messages_.push_back(std::move(message));
}

void ScriptEngine::flush_messages() {
    auto batch = std::exchange(pending_messages_, {});
    for (const auto& msg : batch) {
        for (auto& [id, script] : scripts_) {
            if (id != msg.sender && script->owner() == msg.owner && msg.owner != PersonId{}) {
                script->on_message(msg.name, msg.value);
            }
        }
    }
}

}  // namespace vw::scripting
