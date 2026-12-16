#pragma once

#include <VWLoose/Things/ModelMeshBank.hpp>
#include <VWShared/Avatar/Vector3.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Things/ThingAnim.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

namespace vw::client {

/// Client-side store & keyframe evaluator for script-driven named-part animations and solidity masks.
class ThingAnimBook {
public:
    struct EvaluatedPose {
        physics::Real3 pivot{};
        physics::Real3 offset{};
        physics::Turn turn{};
    };
    struct SeatedRef {
        ThingId thing{};
        things::ThingSeat seat{};
    };

    void apply(things::ThingAnimState state, double local_now_sec) {
        const auto id = state.thing;
        auto& slot = entries_[id];
        if (slot.state.disabled_parts_mask != state.disabled_parts_mask) {
            ++mask_revision_;
        }
        slot.state = std::move(state);
        slot.received_at = local_now_sec;
    }

    [[nodiscard]] std::uint64_t disabled_parts_mask(ThingId id) const {
        const auto it = entries_.find(id);
        return it != entries_.end() ? it->second.state.disabled_parts_mask : 0U;
    }

    [[nodiscard]] std::uint64_t mask_revision() const { return mask_revision_; }

    [[nodiscard]] std::span<const things::ThingMenuOption> menu_options(ThingId id) const {
        const auto it = entries_.find(id);
        return it != entries_.end() ? std::span<const things::ThingMenuOption>{it->second.state.menu_options}
                                    : std::span<const things::ThingMenuOption>{};
    }

    [[nodiscard]] std::span<const things::ThingSeat> seats(ThingId id) const {
        const auto it = entries_.find(id);
        return it != entries_.end() ? std::span<const things::ThingSeat>{it->second.state.seats}
                                    : std::span<const things::ThingSeat>{};
    }

    [[nodiscard]] std::span<const things::PartControl> controls(ThingId id) const {
        const auto it = entries_.find(id);
        return it != entries_.end() ? std::span<const things::PartControl>{it->second.state.controls}
                                    : std::span<const things::PartControl>{};
    }

    [[nodiscard]] std::optional<SeatedRef> find_seat_of(PlayerId player) const {
        if (player == PlayerId{}) { return std::nullopt; }
        for (const auto& [id, entry] : entries_) {
            for (const auto& seat : entry.state.seats) {
                if (seat.occupant == player) {
                    return SeatedRef{id, seat};
                }
            }
        }
        return std::nullopt;
    }

    void set_local_override(ThingId id, std::uint32_t part_id, float rx, float ry, float rz) {
        auto& slot = entries_[id];
        slot.state.thing = id;
        std::erase_if(slot.local_overrides, [&](const auto& o) { return o.part_id == part_id; });
        slot.local_overrides.push_back({.part_id = part_id, .rx = rx, .ry = ry, .rz = rz});
    }

    void clear_local_override(ThingId id, std::uint32_t part_id) {
        if (const auto it = entries_.find(id); it != entries_.end()) {
            std::erase_if(it->second.local_overrides, [&](const auto& o) { return o.part_id == part_id; });
        }
    }

    [[nodiscard]] bool has_motion(ThingId id) const {
        const auto it = entries_.find(id);
        return it != entries_.end() &&
               (!it->second.state.animations.empty() || !it->second.state.overrides.empty() ||
                !it->second.local_overrides.empty());
    }

    /// Evaluates per-part poses (`out.size() == mesh.parts.size()`) for `id` at `local_now_sec`.
    /// Returns false if `id` has no active animation or override.
    [[nodiscard]] bool evaluate(ThingId id, const loose::ModelMeshEntry& mesh,
                                const avatar::Vector3& thing_size, double local_now_sec,
                                std::vector<EvaluatedPose>& out) const {
        if (mesh.parts.empty()) {
            return false;
        }
        const auto it = entries_.find(id);
        if (it == entries_.end() ||
            (it->second.state.animations.empty() && it->second.state.overrides.empty() &&
             it->second.local_overrides.empty())) {
            return false;
        }
        const auto& entry = it->second;
        out.resize(mesh.parts.size());
        for (std::size_t i = 0; i < mesh.parts.size(); ++i) {
            out[i] = {.pivot = mesh.parts[i].pivot, .offset = {}, .turn = {}};
        }
        const float server_now =
            entry.state.server_time + static_cast<float>(std::max(0.0, local_now_sec - entry.received_at));
        for (const auto& active : entry.state.animations) {
            const auto* clip = mesh.find_animation(active.name);
            if (clip == nullptr) {
                continue;
            }
            float t = (server_now - active.started_at) * active.speed;
            if (clip->duration > 1e-5F) {
                if (active.loop) {
                    t = std::fmod(t, clip->duration);
                    if (t < 0.0F) { t += clip->duration; }
                } else {
                    t = std::clamp(t, 0.0F, clip->duration);
                }
            } else {
                t = 0.0F;
            }
            for (const auto& tr : clip->tracks) {
                if (tr.part == 0 || tr.part > out.size() || tr.times.empty()) {
                    continue;
                }
                auto& pose = out[tr.part - 1U];
                const auto [i0, i1, alpha] = bracket(tr.times, t);
                if (!tr.translations.empty()) {
                    const auto& a = tr.translations[i0];
                    const auto& b = tr.translations[i1];
                    pose.offset.x += a.x + (b.x - a.x) * alpha;
                    pose.offset.y += a.y + (b.y - a.y) * alpha;
                    pose.offset.z += a.z + (b.z - a.z) * alpha;
                }
                if (!tr.rotations.empty()) {
                    const auto q = nlerp(tr.rotations[i0], tr.rotations[i1], alpha);
                    pose.turn = (q * pose.turn).normalized();
                }
            }
        }
        const float sx = std::max(thing_size.x, 1e-3F);
        const float sy = std::max(thing_size.y, 1e-3F);
        const float sz = std::max(thing_size.z, 1e-3F);
        auto apply_ov = [&](const things::PartOverride& ov) {
            if (ov.part_id == 0U || ov.part_id > out.size()) { return; }
            auto& pose = out[ov.part_id - 1U];
            pose.offset.x += ov.px / sx;
            pose.offset.y += ov.py / sy;
            pose.offset.z += ov.pz / sz;
            pose.turn = (euler_deg(ov.rx, ov.ry, ov.rz) * pose.turn).normalized();
        };
        for (const auto& ov : entry.state.overrides) {
            const bool shadowed = std::ranges::any_of(
                entry.local_overrides, [&](const auto& lo) { return lo.part_id == ov.part_id; });
            if (!shadowed) { apply_ov(ov); }
        }
        for (const auto& ov : entry.local_overrides) { apply_ov(ov); }
        return true;
    }

private:
    struct Entry {
        things::ThingAnimState state;
        std::vector<things::PartOverride> local_overrides;
        double received_at = 0.0;
    };
    struct Bracket {
        std::size_t i0 = 0;
        std::size_t i1 = 0;
        float alpha = 0.0F;
    };

    [[nodiscard]] static Bracket bracket(const std::vector<float>& times, float t) {
        if (times.size() == 1 || t <= times.front()) { return {0, 0, 0.0F}; }
        if (t >= times.back()) { return {times.size() - 1, times.size() - 1, 0.0F}; }
        const auto hi = static_cast<std::size_t>(std::upper_bound(times.begin(), times.end(), t) - times.begin());
        const auto lo = hi - 1;
        const float span = times[hi] - times[lo];
        return {lo, hi, span > 1e-6F ? std::clamp((t - times[lo]) / span, 0.0F, 1.0F) : 0.0F};
    }

    [[nodiscard]] static physics::Turn nlerp(const physics::Turn& a, const physics::Turn& b, float t) {
        const float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
        const float s = dot < 0.0F ? -1.0F : 1.0F;
        return physics::Turn{a.x + (s * b.x - a.x) * t, a.y + (s * b.y - a.y) * t,
                             a.z + (s * b.z - a.z) * t, a.w + (s * b.w - a.w) * t}.normalized();
    }

    [[nodiscard]] static physics::Turn euler_deg(float rx, float ry, float rz) {
        constexpr float kRad = std::numbers::pi_v<float> / 180.0F;
        const float hx = rx * kRad * 0.5F, hy = ry * kRad * 0.5F, hz = rz * kRad * 0.5F;
        const physics::Turn qx{std::sin(hx), 0.0F, 0.0F, std::cos(hx)};
        const physics::Turn qy{0.0F, std::sin(hy), 0.0F, std::cos(hy)};
        const physics::Turn qz{0.0F, 0.0F, std::sin(hz), std::cos(hz)};
        return (qy * (qx * qz)).normalized();
    }

    std::unordered_map<ThingId, Entry> entries_;
    std::uint64_t mask_revision_ = 0;
};

}  // namespace vw::client
