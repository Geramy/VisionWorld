#include "GlbAnimations.hpp"

#include "GlbLists.hpp"
#include "GlbNumbers.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace vw::scan {
namespace {

avatar::Rotation mul(const avatar::Rotation& a, const avatar::Rotation& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

avatar::Rotation normalized(const std::array<float, 4>& q) {
    const float len = std::hypot(std::hypot(q[0], q[1]), std::hypot(q[2], q[3]));
    return len > 1e-6F ? avatar::Rotation{q[0] / len, q[1] / len, q[2] / len, q[3] / len}
                       : avatar::Rotation{};
}

}  // namespace

void GlbAnimations::read(const GlbData& data,
                         const std::unordered_map<std::size_t, NodeRest>& nodes, Model& model) {
    const auto anim_count = std::min(data.count("animations"), kMaxAnimations);
    if (anim_count == 0 || nodes.empty()) {
        return;
    }
    const GlbLists lists(data);
    for (std::size_t a = 0; a < anim_count; ++a) {
        const auto anim_map = data.entry("animations", a);
        const auto channels = anim_map["channels"].AsVector();
        const auto samplers = anim_map["samplers"].AsVector();
        Model::Animation clip;
        clip.name = anim_map["name"].AsString().str();
        if (clip.name.empty()) {
            clip.name = "Animation_" + std::to_string(a);
        }
        for (std::size_t c = 0; c < channels.size(); ++c) {
            const auto ch = channels[c].AsMap();
            const auto target = ch["target"].AsMap();
            const auto node_idx = GlbNumbers::whole(target["node"]);
            const auto sampler_idx = GlbNumbers::whole(ch["sampler"]);
            if (!node_idx || !sampler_idx || *sampler_idx >= samplers.size()) {
                continue;
            }
            const auto rest_it = nodes.find(*node_idx);
            if (rest_it == nodes.end() || rest_it->second.part == 0) {
                continue;
            }
            const std::string path = target["path"].AsString().str();
            if (path != "translation" && path != "rotation") {
                continue;
            }
            const auto sampler = samplers[*sampler_idx].AsMap();
            const auto in_acc = GlbNumbers::whole(sampler["input"]);
            const auto out_acc = GlbNumbers::whole(sampler["output"]);
            if (!in_acc || !out_acc) {
                continue;
            }
            auto times = lists.scalars(*in_acc);
            if (times.empty() || times.size() > kMaxKeyframes) {
                continue;
            }
            const auto& rest = rest_it->second;
            Model::AnimTrack track;
            track.part = rest.part;
            track.times = std::move(times);
            if (path == "translation") {
                const auto raw = lists.floats<3>(*out_acc);
                if (raw.size() != track.times.size()) {
                    continue;
                }
                const auto rest_world = rest.parent.point(rest.translation);
                track.translations.reserve(raw.size());
                for (const auto& t : raw) {
                    const auto w = rest.parent.point(t);
                    track.translations.push_back({w.x - rest_world.x, w.y - rest_world.y, w.z - rest_world.z});
                }
            } else {
                const auto raw = lists.floats<4>(*out_acc);
                if (raw.size() != track.times.size()) {
                    continue;
                }
                const auto p_rot = rest.parent.rotation();
                const auto p_inv = p_rot.inverse();
                const auto r0_inv = rest.rotation.inverse();
                track.rotations.reserve(raw.size());
                for (const auto& q_raw : raw) {
                    const auto qk = normalized(q_raw);
                    const auto dq = mul(mul(p_rot, mul(qk, r0_inv)), p_inv);
                    track.rotations.push_back({dq.x, dq.y, dq.z, dq.w});
                }
            }
            clip.duration = std::max(clip.duration, track.times.back());
            clip.tracks.push_back(std::move(track));
        }
        if (!clip.tracks.empty()) {
            model.animations.push_back(std::move(clip));
        }
    }
}

}  // namespace vw::scan
