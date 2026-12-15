#pragma once

#include <VWLoose/Things/ModelMeshBank.hpp>
#include <VWScripting/Core/ScriptHost.hpp>
#include <VWServer/Scripting/ThingInteractDesk.hpp>
#include <VWShared/Core/Sha256.hpp>
#include <VWShared/Things/ThingAnim.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace vw::server {

/// Tracks script-driven attached animations, procedural part transforms, and per-part collision
/// solidity masks for placed objects, and produces `ThingAnimState` updates for nearby clients.
class ThingAnimDesk {
public:
    void set_meshes(std::shared_ptr<loose::ModelMeshBank> meshes) { meshes_ = std::move(meshes); }

    void note_model(ThingId id, const Sha256::Digest& file) { models_[id] = file; }
    void forget(ThingId id) {
        if (interact_) { interact_->forget_thing(id); }
        models_.erase(id);
        states_.erase(id);
        dirty_.erase(id);
    }
    void forget_player(PlayerId player) {
        if (interact_) { interact_->forget_player(player); }
    }
    [[nodiscard]] bool is_seated(PlayerId player) const {
        return interact_ && interact_->is_seated(player);
    }
    bool stand_player(ThingId id, PlayerId player) {
        return interact_ && interact_->stand(id, player);
    }
    void apply_control_pose(ThingId id, std::uint32_t part_id, float vx, float vy) {
        if (interact_) { interact_->apply_control_pose(id, part_id, vx, vy); }
    }

    void advance(double dt) {
        if (dt > 0.0) {
            clock_ += static_cast<float>(dt);
        }
    }

    [[nodiscard]] std::uint64_t disabled_parts_mask(ThingId id) const {
        const auto it = states_.find(id);
        return it != states_.end() ? it->second.disabled_parts_mask : 0U;
    }

    [[nodiscard]] std::string resolve_part_name(ThingId id, std::uint32_t part_id,
                                                std::string_view fallback) const {
        if (const auto entry = mesh_of(id)) {
            if (const auto name = entry->part_name(part_id); !name.empty()) {
                return std::string{name};
            }
        }
        return std::string{fallback};
    }

    [[nodiscard]] std::uint32_t resolve_part_id(ThingId id, std::uint32_t part_id,
                                                std::string_view part_name) const {
        if (part_id > 0U) {
            return part_id;
        }
        if (const auto entry = mesh_of(id); entry && !part_name.empty()) {
            return entry->find_part(part_name);
        }
        return 0U;
    }

    /// Connects animation, part-manipulation, menu, seat, and control callbacks on `host`.
    void bind_host(scripting::ScriptHost& host,
                   ThingInteractDesk::SeatEventFn on_sit = {},
                   ThingInteractDesk::SeatEventFn on_stand = {}) {
        interact_.emplace(ThingInteractDesk::Hooks{
            .states = states_,
            .dirty = dirty_,
            .clock = clock_,
            .resolve_part = [this](ThingId id, std::uint32_t pid, std::string_view name) {
                return resolve_part_id(id, pid, name);
            },
            .on_sit = std::move(on_sit),
            .on_stand = std::move(on_stand),
        });
        interact_->bind_host(host);
        host.play_animation = [this](ThingId id, const std::string& name, bool loop, double speed) {
            if (name.empty() || name.size() > things::kMaxPartNameBytes) {
                return false;
            }
            auto& st = state_for(id);
            std::erase_if(st.animations, [&](const auto& a) { return a.name == name; });
            if (st.animations.size() >= things::kMaxActiveAnims) {
                st.animations.erase(st.animations.begin());
            }
            st.animations.push_back({.name = name,
                                     .started_at = clock_,
                                     .speed = static_cast<float>(speed),
                                     .loop = loop});
            st.server_time = clock_;
            dirty_.insert(id);
            return true;
        };
        host.stop_animation = [this](ThingId id, const std::string& name) {
            const auto it = states_.find(id);
            if (it == states_.end()) {
                return;
            }
            if (name.empty()) {
                it->second.animations.clear();
            } else {
                std::erase_if(it->second.animations, [&](const auto& a) { return a.name == name; });
            }
            it->second.server_time = clock_;
            dirty_.insert(id);
        };
        host.set_part_transform = [this](ThingId id, std::uint32_t pid, const std::string& pname,
                                         scripting::ScriptVec3 pos, scripting::ScriptVec3 rot) {
            const auto resolved = resolve_part_id(id, pid, pname);
            if (resolved == 0U || resolved > 255U) {
                return false;
            }
            auto& st = state_for(id);
            std::erase_if(st.overrides, [&](const auto& o) { return o.part_id == resolved; });
            if (st.overrides.size() >= things::kMaxPartOverrides) {
                return false;
            }
            st.overrides.push_back({.part_id = resolved,
                                    .px = static_cast<float>(pos.x),
                                    .py = static_cast<float>(pos.y),
                                    .pz = static_cast<float>(pos.z),
                                    .rx = static_cast<float>(rot.x),
                                    .ry = static_cast<float>(rot.y),
                                    .rz = static_cast<float>(rot.z)});
            st.server_time = clock_;
            dirty_.insert(id);
            return true;
        };
        host.set_part_solid = [this](ThingId id, std::uint32_t pid, const std::string& pname,
                                     bool solid) {
            const auto resolved = resolve_part_id(id, pid, pname);
            if (resolved == 0U || resolved >= 64U) {
                return false;
            }
            auto& st = state_for(id);
            const std::uint64_t bit = 1ULL << resolved;
            st.disabled_parts_mask = solid ? (st.disabled_parts_mask & ~bit)
                                           : (st.disabled_parts_mask | bit);
            st.server_time = clock_;
            dirty_.insert(id);
            return true;
        };
        host.get_parts = [this](ThingId id) {
            std::vector<scripting::ScriptPartInfo> out;
            if (const auto entry = mesh_of(id)) {
                for (std::size_t i = 0; i < entry->parts.size(); ++i) {
                    out.push_back({static_cast<std::uint32_t>(i + 1U), entry->parts[i].name});
                }
            }
            return out;
        };
        host.get_animations = [this](ThingId id) {
            std::vector<scripting::ScriptAnimInfo> out;
            if (const auto entry = mesh_of(id)) {
                for (const auto& clip : entry->animations) {
                    out.push_back({clip.name, static_cast<double>(clip.duration)});
                }
            }
            return out;
        };
    }

    [[nodiscard]] std::vector<things::ThingAnimState> drain_dirty() {
        std::vector<things::ThingAnimState> out;
        out.reserve(dirty_.size());
        for (const auto id : dirty_) {
            if (const auto it = states_.find(id); it != states_.end()) {
                auto copy = it->second;
                copy.server_time = clock_;
                out.push_back(std::move(copy));
            }
        }
        dirty_.clear();
        return out;
    }

    [[nodiscard]] std::vector<things::ThingAnimState> snapshot_all() const {
        std::vector<things::ThingAnimState> out;
        out.reserve(states_.size());
        for (const auto& [id, st] : states_) {
            auto copy = st;
            copy.server_time = clock_;
            out.push_back(std::move(copy));
        }
        return out;
    }

private:
    [[nodiscard]] std::shared_ptr<const loose::ModelMeshEntry> mesh_of(ThingId id) const {
        if (!meshes_) {
            return nullptr;
        }
        const auto it = models_.find(id);
        return it != models_.end() ? meshes_->find(it->second) : nullptr;
    }

    things::ThingAnimState& state_for(ThingId id) {
        auto& st = states_[id];
        st.thing = id;
        return st;
    }

    std::shared_ptr<loose::ModelMeshBank> meshes_;
    std::unordered_map<ThingId, Sha256::Digest> models_;
    std::unordered_map<ThingId, things::ThingAnimState> states_;
    std::unordered_set<ThingId> dirty_;
    float clock_ = 0.0F;
    std::optional<ThingInteractDesk> interact_;
};

}  // namespace vw::server
