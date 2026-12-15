#pragma once

#include <VWScripting/Core/ScriptHost.hpp>
#include <VWShared/Things/ThingAnim.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace vw::server {

/// Manages script-defined quick-tap menus, multi-chair seating, and physical hand controls
/// inside `ThingAnimState` entries owned by `ThingAnimDesk`.
class ThingInteractDesk {
public:
    using StateMap = std::unordered_map<ThingId, things::ThingAnimState>;
    using DirtySet = std::unordered_set<ThingId>;
    using ResolvePartFn = std::function<std::uint32_t(ThingId, std::uint32_t, std::string_view)>;
    using SeatEventFn = std::function<void(ThingId, PlayerId, std::string_view)>;

    struct Hooks {
        StateMap& states;
        DirtySet& dirty;
        float& clock;
        ResolvePartFn resolve_part;
        SeatEventFn on_sit;
        SeatEventFn on_stand;
    };

    explicit ThingInteractDesk(Hooks hooks) : hooks_(std::move(hooks)) {}

    void bind_host(scripting::ScriptHost& host) {
        host.set_menu = [this](ThingId id, const std::vector<things::ThingMenuOption>& options) {
            auto& st = state_for(id);
            st.menu_options.clear();
            for (const auto& o : options) {
                if (st.menu_options.size() >= things::kMaxMenuOptions) { break; }
                if (!o.id.empty() && o.id.size() <= things::kMaxPartNameBytes &&
                    o.label.size() <= things::kMaxPartNameBytes &&
                    o.symbol.size() <= things::kMaxPartNameBytes) {
                    st.menu_options.push_back(o);
                }
            }
            mark_dirty(id);
        };
        host.add_menu_option = [this](ThingId id, const things::ThingMenuOption& opt) {
            if (opt.id.empty() || opt.id.size() > things::kMaxPartNameBytes ||
                opt.label.size() > things::kMaxPartNameBytes ||
                opt.symbol.size() > things::kMaxPartNameBytes) {
                return false;
            }
            auto& st = state_for(id);
            std::erase_if(st.menu_options, [&](const auto& m) { return m.id == opt.id; });
            if (st.menu_options.size() >= things::kMaxMenuOptions) { return false; }
            st.menu_options.push_back(opt);
            mark_dirty(id);
            return true;
        };
        host.add_seat = [this](ThingId id, const things::ThingSeat& seat) {
            if (seat.id.empty() || seat.id.size() > things::kMaxPartNameBytes) { return false; }
            auto& st = state_for(id);
            for (auto& existing : st.seats) {
                if (existing.id == seat.id) {
                    existing.ox = seat.ox; existing.oy = seat.oy; existing.oz = seat.oz;
                    existing.yaw_deg = seat.yaw_deg;
                    mark_dirty(id);
                    return true;
                }
            }
            if (st.seats.size() >= things::kMaxSeats) { return false; }
            st.seats.push_back(seat);
            mark_dirty(id);
            return true;
        };
        host.clear_seats = [this](ThingId id) {
            const auto it = hooks_.states.find(id);
            if (it == hooks_.states.end()) { return; }
            for (const auto& s : it->second.seats) {
                if (s.occupant != PlayerId{}) { seated_.erase(s.occupant); }
            }
            it->second.seats.clear();
            mark_dirty(id);
        };
        host.sit_player = [this](ThingId id, PlayerId player, const std::string& wanted) {
            return sit(id, player, wanted);
        };
        host.stand_player = [this](ThingId id, PlayerId player) { return stand(id, player); };
        host.get_seats = [this](ThingId id) {
            const auto it = hooks_.states.find(id);
            return it != hooks_.states.end() ? it->second.seats : std::vector<things::ThingSeat>{};
        };
        host.add_control = [this](ThingId id, const std::string& name, const things::PartControl& ctrl) {
            auto c = ctrl;
            c.part_id = hooks_.resolve_part(id, ctrl.part_id, name);
            if (c.part_id == 0U || c.part_id > 255U) { return false; }
            c.reach = std::clamp(c.reach, 0.05F, 2.0F);
            auto& st = state_for(id);
            std::erase_if(st.controls, [&](const auto& e) { return e.part_id == c.part_id; });
            if (st.controls.size() >= things::kMaxPartControls) { return false; }
            st.controls.push_back(c);
            mark_dirty(id);
            return true;
        };
        host.clear_controls = [this](ThingId id) {
            const auto it = hooks_.states.find(id);
            if (it == hooks_.states.end()) { return; }
            it->second.controls.clear();
            mark_dirty(id);
        };
    }

    [[nodiscard]] std::optional<std::string> sit(ThingId id, PlayerId player,
                                                 std::string_view wanted = {}) {
        if (player == PlayerId{}) { return std::nullopt; }
        const auto it = hooks_.states.find(id);
        if (it == hooks_.states.end() || it->second.seats.empty()) { return std::nullopt; }
        auto& seats = it->second.seats;
        things::ThingSeat* chosen = nullptr;
        if (!wanted.empty()) {
            for (auto& s : seats) {
                if (s.id == wanted && (s.occupant == PlayerId{} || s.occupant == player)) {
                    chosen = &s;
                    break;
                }
            }
        } else {
            // If already seated on this object, keep their seat; otherwise take the first free seat.
            for (auto& s : seats) {
                if (s.occupant == player) { return s.id; }
            }
            for (auto& s : seats) {
                if (s.occupant == PlayerId{}) { chosen = &s; break; }
            }
        }
        if (chosen == nullptr) { return std::nullopt; }
        if (const auto prev = seated_.find(player); prev != seated_.end() && prev->second != id) {
            static_cast<void>(stand(prev->second, player));
        }
        for (auto& s : seats) {
            if (s.occupant == player && &s != chosen) { s.occupant = PlayerId{}; }
        }
        chosen->occupant = player;
        seated_[player] = id;
        mark_dirty(id);
        if (hooks_.on_sit) { hooks_.on_sit(id, player, chosen->id); }
        return chosen->id;
    }

    bool stand(ThingId id, PlayerId player) {
        const auto it = hooks_.states.find(id);
        if (it == hooks_.states.end()) { return false; }
        for (auto& s : it->second.seats) {
            if (s.occupant == player) {
                const std::string seat_id = s.id;
                s.occupant = PlayerId{};
                seated_.erase(player);
                mark_dirty(id);
                if (hooks_.on_stand) { hooks_.on_stand(id, player, seat_id); }
                return true;
            }
        }
        return false;
    }

    void forget_thing(ThingId id) {
        const auto it = hooks_.states.find(id);
        if (it == hooks_.states.end()) { return; }
        for (const auto& s : it->second.seats) {
            if (s.occupant != PlayerId{}) { seated_.erase(s.occupant); }
        }
    }

    void forget_player(PlayerId player) {
        if (const auto it = seated_.find(player); it != seated_.end()) {
            const auto id = it->second;
            static_cast<void>(stand(id, player));
        }
    }

    /// Applies live control deflection `(vx, vy)` to the part's visual override immediately.
    void apply_control_pose(ThingId id, std::uint32_t part_id, float vx, float vy) {
        const auto it = hooks_.states.find(id);
        if (it == hooks_.states.end()) { return; }
        const things::PartControl* ctrl = nullptr;
        for (const auto& c : it->second.controls) {
            if (c.part_id == part_id) { ctrl = &c; break; }
        }
        if (ctrl == nullptr) { return; }
        float rx = 0.0F, ry = 0.0F, rz = 0.0F;
        if (ctrl->mode == things::PartControlMode::Joystick) {
            const float tx = std::clamp(vx, -1.0F, 1.0F);
            const float ty = std::clamp(vy, -1.0F, 1.0F);
            rz = (tx >= 0.0F ? tx * ctrl->max_x : -tx * ctrl->min_x);
            rx = (ty >= 0.0F ? ty * ctrl->max_y : -ty * ctrl->min_y);
        } else if (ctrl->mode == things::PartControlMode::Lever) {
            const float u = std::clamp(vx, 0.0F, 1.0F);
            rx = ctrl->min_x + u * (ctrl->max_x - ctrl->min_x);
        } else {
            const float u = std::clamp(vx, -1.0F, 1.0F);
            ry = 0.5F * (ctrl->min_x + ctrl->max_x) + 0.5F * u * (ctrl->max_x - ctrl->min_x);
        }
        auto& ovs = it->second.overrides;
        std::erase_if(ovs, [&](const auto& o) { return o.part_id == part_id; });
        if (ovs.size() < things::kMaxPartOverrides) {
            ovs.push_back({.part_id = part_id, .rx = rx, .ry = ry, .rz = rz});
        }
        mark_dirty(id);
    }

    [[nodiscard]] bool is_seated(PlayerId player) const { return seated_.contains(player); }

private:
    things::ThingAnimState& state_for(ThingId id) {
        auto& st = hooks_.states[id];
        st.thing = id;
        return st;
    }
    void mark_dirty(ThingId id) {
        hooks_.states[id].server_time = hooks_.clock;
        hooks_.dirty.insert(id);
    }

    Hooks hooks_;
    std::unordered_map<PlayerId, ThingId> seated_;
};

}  // namespace vw::server
