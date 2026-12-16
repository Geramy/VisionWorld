#pragma once

#include <VWLand/Storage/LandChanges.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>
#include <VWScripting/Runtime/ScriptEngine.hpp>
#include <VWLoose/Things/ThingBodyId.hpp>
#include <VWServer/Loose/LooseKeeper.hpp>
#include <VWServer/Scripting/ScriptDesk.hpp>
#include <VWServer/Scripting/ScriptPhysics.hpp>
#include <VWServer/Scripting/ThingAnimDesk.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Objects/VWScriptRequestPacket.hpp>
#include <VWShared/Packets/Objects/VWScriptStatePacket.hpp>
#include <VWShared/Packets/Objects/VWThingAnimPacket.hpp>
#include <VWShared/Packets/Objects/VWThingClickPacket.hpp>

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace vw::server {

/// Runs server-side Luau scripts alongside LooseKeeper and SessionTable.
/// Scripts control physics objects directly and may control a player ONLY while that player
/// wears the scripted object on their avatar or HUD.
template <typename Transport>
class ScriptKeeper {
public:
    ScriptKeeper(LooseKeeper<Transport>& loose, SessionTable& sessions)
        : loose_(loose), sessions_(sessions), engine_(make_host()) {}

    [[nodiscard]] std::optional<scripting::ScriptError> load(ThingId thing, PersonId owner,
                                                             std::string_view source, bool is_new_spawn = false) {
        return engine_.load(thing, owner, source, is_new_spawn);
    }
    void unload(ThingId thing) { engine_.unload(thing); physics_.forget(thing); anims_.forget(thing); }
    void attach(ThingId thing, PlayerId player, std::string_view point, bool is_hud) { engine_.attach(thing, player, point, is_hud); }
    void detach(ThingId thing, PlayerId player) { engine_.detach(thing, player); }
    void set_meshes(std::shared_ptr<loose::ModelMeshBank> meshes) { anims_.set_meshes(std::move(meshes)); }
    void sync_things(const std::vector<std::optional<land::LandChanges>>& stored) {
        for (const auto& entry : stored) {
            if (!entry) continue;
            for (const auto id : entry->things.gone) {
                engine_.unload(id); physics_.forget(id); desk_.forget_thing(id); anims_.forget(id); holds_.erase(id);
            }
            for (const auto& placed : entry->things.put) {
                holds_[placed.thing.id] = placed.thing.hold;
                if (placed.thing.form.model) anims_.note_model(placed.thing.id, placed.thing.form.model->file);
            }
        }
    }
    void step(double dt) { anims_.advance(dt); physics_.step(loose_.desk().world(), engine_, dt); engine_.step(dt); }
    void broadcast_anims(Transport& transport) {
        for (auto& st : anims_.drain_dirty()) {
            const packets::VWThingAnimPacket pkt{std::move(st)};
            for (const auto& [peer, _] : sessions_) transport.send(peer, pkt);
        }
    }
    void greet(Transport& transport, PeerId peer) const {
        for (auto& st : anims_.snapshot_all()) transport.send(peer, packets::VWThingAnimPacket{std::move(st)});
    }
    void hear_click(Transport& transport, const PlayerSession& from,
                    const packets::VWThingClickPacket& packet, const auto& ownership) {
        const auto& click = packet.click();
        const auto* placed = ownership.books().things.things().find(click.thing);
        if (placed == nullptr) return;
        if (placed->thing.form.model) anims_.note_model(click.thing, placed->thing.form.model->file);
        if (click.action == "stand") {
            static_cast<void>(anims_.stand_player(click.thing, from.player()));
        } else if (click.action.starts_with("menu:")) {
            engine_.dispatch_menu_action(click.thing, from.player(), click.action.substr(5));
        } else if (click.action == "control" || click.action == "control_end") {
            const auto pid = anims_.resolve_part_id(click.thing, click.part_id, click.part_name);
            const auto pname = anims_.resolve_part_name(click.thing, pid, click.part_name);
            anims_.apply_control_pose(click.thing, pid, click.value_x, click.value_y);
            engine_.dispatch_control(click.thing, from.player(), pid, pname,
                                     click.value_x, click.value_y, click.action == "control");
        } else {
            const auto pid = anims_.resolve_part_id(click.thing, click.part_id, click.part_name);
            const auto pname = anims_.resolve_part_name(click.thing, pid, click.part_name);
            engine_.dispatch_click(click.thing, from.player(), pid, pname);
        }
        broadcast_anims(transport);
    }
    void poll_ai(Transport& transport) {
        for (auto& out : desk_.poll_ai())
            transport.send(out.peer, packets::VWScriptStatePacket{out.request_id, std::move(out.state)});
    }
    void hear(Transport& transport, const PlayerSession& from,
              const packets::VWScriptRequestPacket& packet, const auto& ownership) {
        const auto access = [&](PersonId caller, ThingId id) -> ScriptDesk::ObjectAccess {
            const auto* placed = ownership.books().things.things().find(id);
            if (placed == nullptr || placed->thing.owner != caller) return {false, {}};
            return {true, "{\"id\":" + std::to_string(static_cast<std::uint64_t>(id)) +
                              ",\"hold\":" + std::to_string(static_cast<int>(placed->thing.hold)) +
                              ",\"interactable\":" + (placed->thing.interactable ? "true}" : "false}")};
        };
        if (const auto* placed = ownership.books().things.things().find(packet.body().thing);
            placed != nullptr && placed->thing.form.model)
            anims_.note_model(placed->thing.id, placed->thing.form.model->file);
        auto out = desk_.handle(from.peer(), from.person(), packet.request(), packet.body(), access);
        transport.send(out.peer, packets::VWScriptStatePacket{out.request_id, std::move(out.state)});
        broadcast_anims(transport);
    }
    void left(PeerId peer, PlayerId player = PlayerId{}) {
        desk_.forget_peer(peer); if (player != PlayerId{}) anims_.forget_player(player);
    }
    [[nodiscard]] ScriptDesk& desk() { return desk_; }
    [[nodiscard]] ScriptPhysics& physics() { return physics_; }
    [[nodiscard]] ThingAnimDesk& anims() { return anims_; }

    struct PlayerEffect {
        scripting::ScriptVec3 pending_impulse{};
        std::optional<scripting::ScriptVec3> velocity_override;
        double gravity_scale = 1.0;
    };
    [[nodiscard]] std::optional<PlayerEffect> take_player_effect(PlayerId player) {
        const auto it = player_effects_.find(player);
        if (it == player_effects_.end()) return std::nullopt;
        auto effect = it->second;
        it->second.pending_impulse = {}; it->second.velocity_override.reset();
        return effect;
    }
    [[nodiscard]] scripting::ScriptEngine& engine() { return engine_; }
    [[nodiscard]] const scripting::ScriptEngine& engine() const { return engine_; }
private:
    [[nodiscard]] static std::optional<physics::BodyId> body_of(ThingId id) { return loose::body_id_of(id); }
    [[nodiscard]] PlayerSession* find_session(PlayerId id) const {
        for (const auto& [peer, session] : sessions_) if (session.player() == id) return sessions_.find(peer);
        return nullptr;
    }
    [[nodiscard]] static scripting::PlayerInfo info_of(const PlayerSession& s) {
        const auto p = s.avatar().position();
        return {.id = s.player(), .stable_id = std::to_string(static_cast<std::uint64_t>(s.person())),
                .name = s.display_name(), .person = s.person(),
                .position = {static_cast<double>(p.x()), static_cast<double>(p.y()), static_cast<double>(p.z())}};
    }

    bool push_body(ThingId id, scripting::ScriptVec3 imp) {
        const auto body = body_of(id);
        auto& world = loose_.desk().world();
        const auto view = body ? world.look_at(*body) : std::nullopt;
        if (!view) return false;
        const auto v = globe::LocalFrame::facing_north(view->place).turn_to({imp.x, imp.y, imp.z});
        world.push(*body, {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)});
        return true;
    }

    [[nodiscard]] scripting::ScriptHost make_host() {
        scripting::ScriptHost host;
        host.get_hold = [this](ThingId id) {
            const auto it = holds_.find(id); return it != holds_.end() ? it->second : things::Hold::Fixed;
        };
        host.set_hold = [this](ThingId id, things::Hold next) {
            const auto body = body_of(id);
            if (!body) return false;
            holds_[id] = next;
            auto& world = loose_.desk().world();
            if (next != things::Hold::Loose) { world.remove(*body); return true; }
            if (world.look_at(*body)) return true;
            globe::Place at = globe::Place::above({0.0, 0.0, 1.0}, 1.0);
            for (const auto& [peer, session] : sessions_) {
                static_cast<void>(peer);
                at = place_of(session.avatar().position()).moved({0.5, 0.0, 0.0}, 1.0); break;
            }
            return world.put({.card = {*body, loose::LooseCatalogue::number(loose::LooseKind::Ball)}, .place = at}) == physics::Refusal::None;
        };
        host.apply_impulse = [this](ThingId id, scripting::ScriptVec3 imp) { return push_body(id, imp); };
        host.apply_force = [this](ThingId id, scripting::ScriptVec3 f) { return push_body(id, {f.x / 30.0, f.y / 30.0, f.z / 30.0}); };
        host.set_velocity = [this](ThingId id, scripting::ScriptVec3 vel) {
            const auto body = body_of(id);
            auto& world = loose_.desk().world();
            auto view = body ? world.look_at(*body) : std::nullopt;
            if (!view) return false;
            const auto v = globe::LocalFrame::facing_north(view->place).turn_to({vel.x, vel.y, vel.z});
            view->speed = {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
            world.correct(*view); return true;
        };
        host.get_position = [this](ThingId id) -> scripting::ScriptVec3 {
            const auto body = body_of(id);
            const auto view = body ? loose_.desk().world().look_at(*body) : std::nullopt;
            if (!view) return {};
            const auto p = position_of(view->place);
            return {static_cast<double>(p.x()), static_cast<double>(p.y()), static_cast<double>(p.z())};
        };
        host.get_velocity = [this](ThingId id) -> scripting::ScriptVec3 {
            const auto body = body_of(id);
            const auto view = body ? loose_.desk().world().look_at(*body) : std::nullopt;
            if (!view) return {};
            const auto l = globe::LocalFrame::facing_north(view->place).turn_from({view->speed.x, view->speed.y, view->speed.z});
            return {l.x, l.y, l.z};
        };
        host.find_player = [this](PlayerId id) -> std::optional<scripting::PlayerInfo> {
            const auto* s = find_session(id); return s != nullptr ? std::optional{info_of(*s)} : std::nullopt;
        };
        host.players_near = [this](ThingId, double radius) {
            std::vector<scripting::PlayerInfo> out;
            if (radius > 0.0) for (const auto& [peer, s] : sessions_) { static_cast<void>(peer); out.push_back(info_of(s)); }
            return out;
        };
        host.player_apply_impulse = [this](PlayerId id, scripting::ScriptVec3 imp) {
            if (find_session(id) == nullptr) return false;
            auto& e = player_effects_[id].pending_impulse;
            e.x += imp.x; e.y += imp.y; e.z += imp.z; return true;
        };
        host.player_set_velocity = [this](PlayerId id, scripting::ScriptVec3 vel) {
            if (find_session(id) == nullptr) return false;
            player_effects_[id].velocity_override = vel; return true;
        };
        host.player_set_gravity_scale = [this](PlayerId id, double scale) {
            if (find_session(id) == nullptr) return false;
            player_effects_[id].gravity_scale = std::clamp(scale, 0.0, 4.0); return true;
        };
        host.player_move_to = [this](PlayerId id, scripting::ScriptVec3 d) {
            auto* s = find_session(id);
            if (s == nullptr) return false;
            s->put_at(moved_by(s->avatar().position(), {static_cast<float>(d.x), static_cast<float>(d.y), static_cast<float>(d.z)}),
                      0, s->last_moved_at());
            return true;
        };
        host.save_value = [this](ThingId id, const std::string& k, const scripting::ScriptValue& v) { storage_[id][k] = v; };
        host.load_value = [this](ThingId id, const std::string& k) -> std::optional<scripting::ScriptValue> {
            const auto it = storage_.find(id);
            if (it == storage_.end()) return std::nullopt;
            const auto kv = it->second.find(k);
            return kv != it->second.end() ? std::optional{kv->second} : std::nullopt;
        };
        physics_.bind_host(host, loose_.desk().world());
        anims_.bind_host(host,
                         [this](ThingId id, PlayerId p, std::string_view seat) { engine_.dispatch_sit(id, p, seat); },
                         [this](ThingId id, PlayerId p, std::string_view seat) { engine_.dispatch_stand(id, p, seat); });
        return host;
    }

    LooseKeeper<Transport>& loose_;
    SessionTable& sessions_;
    ScriptPhysics physics_;
    ThingAnimDesk anims_;
    scripting::ScriptEngine engine_;
    ScriptDesk desk_{engine_};
    std::unordered_map<ThingId, things::Hold> holds_;
    std::unordered_map<ThingId, std::unordered_map<std::string, scripting::ScriptValue>> storage_;
    std::unordered_map<PlayerId, PlayerEffect> player_effects_;
};

}  // namespace vw::server
