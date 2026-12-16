#pragma once

#include <VWClient/Render/WorldMoment.hpp>
#include <VWClientCore/Loose/LooseScene.hpp>
#include <VWClientCore/World/FrameTurn.hpp>
#include <VWLoomRender/Backend/LoomWorldRenderer.hpp>
#include <VWLoose/Things/ThingBodyId.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <string_view>
#include <vector>

namespace vw::client {

/// Platform-neutral scene sync from Vision World `WorldMoment` into `LoomWorldRenderer<Chip>`.
/// Caches the 2-level TLAS and 64x64 terrain heightfield across frames when nothing moved.
template <typename Chip>
class LoomSceneSync {
public:
    static constexpr int kTerrainSide = 128;
    static constexpr float kTerrainCell = 4.0F;

    explicit LoomSceneSync(loom_render::LoomWorldRenderer<Chip>& renderer) : renderer_(renderer) {}

    void init_primitives() {
        primitives_ = {renderer_.add_primitive(things::Shape::Box), renderer_.add_primitive(things::Shape::Ball),
                       renderer_.add_primitive(things::Shape::Cylinder), renderer_.add_primitive(things::Shape::Cone),
                       renderer_.add_primitive(things::Shape::Ramp)};
    }

    void sync_terrain(const WorldGround& ground, float eye_x, float eye_z) {
        const float dx = eye_x - terrain_cx_, dz = eye_z - terrain_cz_;
        if (terrain_ready_ && ground.land_number() == land_number_ && (dx * dx + dz * dz) < 64.0F) { return; }
        terrain_cx_ = std::floor(eye_x / kTerrainCell) * kTerrainCell;
        terrain_cz_ = std::floor(eye_z / kTerrainCell) * kTerrainCell;
        terrain_ox_ = terrain_cx_ - 0.5F * static_cast<float>(kTerrainSide - 1) * kTerrainCell;
        terrain_oz_ = terrain_cz_ - 0.5F * static_cast<float>(kTerrainSide - 1) * kTerrainCell;
        heights_.resize(static_cast<std::size_t>(kTerrainSide * kTerrainSide));
        for (int gz = 0; gz < kTerrainSide; ++gz) {
            const float z = terrain_oz_ + static_cast<float>(gz) * kTerrainCell;
            for (int gx = 0; gx < kTerrainSide; ++gx) {
                const float x = terrain_ox_ + static_cast<float>(gx) * kTerrainCell;
                heights_[static_cast<std::size_t>(gz * kTerrainSide + gx)] = ground.height_at(x, z).value_or(ground.sea_level() - 2.0F);
            }
        }
        renderer_.set_terrain_grid(heights_, kTerrainSide);
        land_number_ = ground.land_number();
        terrain_ready_ = true;
    }

    void sync_instances(const WorldMoment& moment, float eye_x = 0.0F, float eye_y = 1.6F,
                        float eye_z = 0.0F, float fwd_x = 0.0F, float fwd_z = -1.0F,
                        const std::array<float, 3>& sun_dir = {0.5F, 0.7F, 0.5F}) {
        const auto cell_x = static_cast<std::int64_t>(std::floor(eye_x / 16.0F));
        const auto cell_z = static_cast<std::int64_t>(std::floor(eye_z / 16.0F));
        constexpr float kTwoPi = 6.2831853F;
        constexpr int kSectors = 12;
        const float yaw = std::atan2(fwd_x, fwd_z);
        const int raw_sec = static_cast<int>(std::floor((yaw + 3.14159265F) * (kSectors / kTwoPi)));
        const int sector = ((raw_sec % kSectors) + kSectors) % kSectors;
        const auto fp = fingerprint(moment, cell_x, cell_z, sector);
        if (tlas_ready_ && fp == last_fp_) { return; }
        last_fp_ = fp;
        tlas_ready_ = true;
        specs_.clear();
        want_models_.clear();
        const float bx = static_cast<float>(cell_x) * 16.0F + 8.0F;
        const float bz = static_cast<float>(cell_z) * 16.0F + 8.0F;
        const float sec_yaw = -3.14159265F + (static_cast<float>(sector) + 0.5F) * (kTwoPi / kSectors);
        const float sfx = std::sin(sec_yaw), sfz = std::cos(sec_yaw);

        const auto scene_turn_inv = FrameTurn::of(moment.scene.frame()).back();
        std::map<physics::BodyId, const ShownThing*> loose_map;
        for (const auto& item : moment.loose) { loose_map.emplace(item.thing, &item); }

        if (moment.things != nullptr) {
            moment.things->for_each([&](const land::CityPlace& city, const things::Thing& thing) {
                const auto sz = thing.form.size.metres();
                std::array<float, 3> pos{};
                std::array<float, 4> rot{0, 0, 0, 1};
                if (thing.hold == things::Hold::Loose) {
                    const auto bid = loose::body_id_of(thing.id);
                    const auto it = bid ? loose_map.find(*bid) : loose_map.end();
                    if (it == loose_map.end()) { return; }
                    const auto p = moment.scene.from(position_of(it->second->place));
                    const auto t = (scene_turn_inv * it->second->turn).normalized();
                    pos = {p.x(), p.y(), p.z()};
                    rot = {t.x, t.y, t.z, t.w};
                    loose_map.erase(it);
                } else {
                    const things::CityFrame cf{city};
                    const auto p = moment.scene.from(cf.world(thing.pose.place));
                    pos = {p.x(), p.y(), p.z()};
                    const float dx = pos[0] - bx, dz = pos[2] - bz;
                    const float d2 = dx * dx + dz * dz;
                    const float max_s = std::max({sz.x, sz.y, sz.z});
                    if (d2 > 87025.0F || (max_s < 0.85F && d2 > 9025.0F) ||
                        (max_s < 2.2F && d2 > 22500.0F)) {
                        return;
                    }
                    // Keep full 24m 360-degree shadow bubble; beyond 24m cull outside generous 130-degree cone
                    if (d2 > 576.0F) {
                        const float proj = dx * sfx + dz * sfz;
                        if (proj + max_s * 0.87F + 16.0F < 0.42F * std::sqrt(d2)) { return; }
                    }
                    const auto ft = FrameTurn::between(moment.scene.frame(), cf.axes());
                    const auto tr = thing.pose.turn.rotation();
                    rot = mul_quat({ft.x, ft.y, ft.z, ft.w}, {tr.x, tr.y, tr.z, tr.w});
                }
                bool use_ov = true;
                std::uint32_t sflags = 0U;
                const auto blas = blas_for(thing.form, moment.meshes, use_ov, sflags);
                if (!blas.valid()) { return; }
                specs_.push_back({blas, pos, rot, {sz.x, sz.y, sz.z}, color_from(thing.form), use_ov, sflags});
            });
        }
        for (const auto& [bid, item] : loose_map) {
            static_cast<void>(bid);
            if (const auto form = LooseScene::form_for(item->kind)) {
                bool use_ov = true;
                std::uint32_t sflags = 0U;
                const auto blas = blas_for(*form, moment.meshes, use_ov, sflags);
                const auto p = moment.scene.from(position_of(item->place));
                const auto t = (scene_turn_inv * item->turn).normalized();
                const auto sz = form->size.metres();
                specs_.push_back({blas, {p.x(), p.y(), p.z()}, {t.x, t.y, t.z, t.w},
                                  {sz.x, sz.y, sz.z}, color_from(*form), use_ov, sflags});
            }
        }
        if (!want_models_.empty() && moment.models != nullptr) {
            moment.models->want(std::move(want_models_));
        }
        const float ground_y = moment.ground.height_at(bx, bz).value_or(moment.ground.sea_level());
        renderer_.set_instances(specs_, {bx, eye_y, bz}, sun_dir, ground_y);
    }

    [[nodiscard]] float terrain_ox() const { return terrain_ox_; }
    [[nodiscard]] float terrain_oz() const { return terrain_oz_; }
    [[nodiscard]] std::size_t instance_count() const { return specs_.size(); }

private:
    static void hash_mix(std::uint64_t& h, std::uint64_t v) {
        h ^= v + 0x9E3779B97F4A7C15ULL + (h << 6U) + (h >> 2U);
    }

    /// Matches Metal `Thing.metal` `kLooks[]` + `linear()` + `painted()` bit-for-bit.
    [[nodiscard]] static loom_render::TriColor color_from(const things::ThingForm& form) {
        struct Look { float r, g, b, mirrors, roughness; };
        static constexpr std::array<Look, 7> kLooks{{
            {0.50F, 0.48F, 0.45F, 0.04F, 0.90F},  // stone
            {0.42F, 0.25F, 0.12F, 0.04F, 0.70F},  // wood
            {0.62F, 0.62F, 0.64F, 0.70F, 0.35F},  // metal
            {0.45F, 0.60F, 0.58F, 0.10F, 0.10F},  // glass
            {0.16F, 0.16F, 0.17F, 0.04F, 0.80F},  // rubber
            {0.66F, 0.80F, 0.90F, 0.08F, 0.20F},  // ice
            {0.70F, 0.66F, 0.60F, 0.02F, 1.00F},  // cloth
        }};
        const std::size_t mi = std::min<std::size_t>(
            static_cast<std::size_t>(form.material) > 0U ? static_cast<std::size_t>(form.material) - 1U : 0U, kLooks.size() - 1U);
        const auto& lk = kLooks[mi];
        const float sr = static_cast<float>((form.color >> 16U) & 0xFFU) / 255.0F;
        const float sg = static_cast<float>((form.color >> 8U) & 0xFFU) / 255.0F;
        const float sb = static_cast<float>(form.color & 0xFFU) / 255.0F;
        const float lr = sr * sr, lg = sg * sg, lb = sb * sb;
        const float t = std::clamp((std::min({lr, lg, lb}) - 0.75F) * 4.0F, 0.0F, 1.0F);
        const float bare = t * t * (3.0F - 2.0F * t);
        const auto pm = static_cast<std::uint32_t>(std::clamp(lk.mirrors, 0.0F, 1.0F) * 255.0F + 0.5F);
        const auto pr = static_cast<std::uint32_t>(std::clamp(lk.roughness, 0.0F, 1.0F) * 255.0F + 0.5F);
        return {(lr * 0.85F) * (1.0F - bare) + lk.r * bare, (lg * 0.85F) * (1.0F - bare) + lk.g * bare,
                (lb * 0.85F) * (1.0F - bare) + lk.b * bare, static_cast<float>((pm << 8U) | pr)};
    }

    [[nodiscard]] static std::array<float, 4> mul_quat(const std::array<float, 4>& a,
                                                       const std::array<float, 4>& b) {
        return {a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1],
                a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
                a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3],
                a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]};
    }

    [[nodiscard]] std::uint64_t fingerprint(const WorldMoment& moment, std::int64_t cx, std::int64_t cz, int sec) const {
        std::uint64_t h = 14695981039346656037ULL;
        hash_mix(h, static_cast<std::uint64_t>(cx)); hash_mix(h, static_cast<std::uint64_t>(cz)); hash_mix(h, static_cast<std::uint64_t>(sec));
        const auto o = moment.scene.origin();
        hash_mix(h, static_cast<std::uint64_t>(o.x())); hash_mix(h, static_cast<std::uint64_t>(o.y())); hash_mix(h, static_cast<std::uint64_t>(o.z()));
        hash_mix(h, model_blas_.size()); hash_mix(h, moment.meshes != nullptr ? moment.meshes->revision() : 0U);
        if (moment.things != nullptr) {
            hash_mix(h, moment.things->squares.size()); hash_mix(h, moment.things->own.size()); hash_mix(h, moment.things->hidden.size());
            for (const auto& [sq, vec] : moment.things->squares) {
                hash_mix(h, reinterpret_cast<std::uintptr_t>(vec.get())); hash_mix(h, vec ? vec->size() : 0U);
                hash_mix(h, static_cast<std::uint64_t>(sq.x) ^ (static_cast<std::uint64_t>(sq.z) << 32U));
            }
        }
        hash_mix(h, moment.loose.size());
        for (const auto& item : moment.loose) {
            const auto p = moment.scene.from(position_of(item.place));
            hash_mix(h, static_cast<std::uint64_t>(std::llround(p.x() * 50.0F)));
            hash_mix(h, static_cast<std::uint64_t>(std::llround(p.y() * 50.0F)));
            hash_mix(h, static_cast<std::uint64_t>(std::llround(p.z() * 50.0F)));
            hash_mix(h, static_cast<std::uint64_t>(std::llround(item.turn.y * 200.0F)));
        }
        return h;
    }

    [[nodiscard]] loom_render::BlasHandle blas_for(const things::ThingForm& form,
                                                   const loose::ModelMeshBank* meshes,
                                                   bool& use_ov, std::uint32_t& shape_flags) {
        if (form.model) {
            if (const auto it = model_blas_.find(form.model->file); it != model_blas_.end()) {
                use_ov = false; shape_flags = 0U; return it->second;
            }
            if (auto entry = meshes != nullptr ? meshes->peek(form.model->file) : nullptr) {
                std::vector<std::string_view> names;
                names.reserve(entry->parts.size());
                for (const auto& p : entry->parts) { names.push_back(p.name); }
                if (const auto h = renderer_.add_mesh(entry->points, entry->indices, entry->tri_parts, names, false,
                                                      entry->tri_colors, entry->uvs); h.valid()) {
                    model_blas_.emplace(form.model->file, h);
                    use_ov = false; shape_flags = 0U; return h;
                }
            }
            if (requested_.insert(form.model->file).second) { want_models_.push_back(*form.model); }
        }
        use_ov = true;
        shape_flags = loom_render::LoomPrimitives::smooth_flag_for(form.shape);
        const auto idx = static_cast<std::size_t>(form.shape);
        return (idx >= 1U && idx <= primitives_.size()) ? primitives_[idx - 1U] : primitives_[0];
    }

    loom_render::LoomWorldRenderer<Chip>& renderer_;
    std::array<loom_render::BlasHandle, 5> primitives_{};
    std::map<Sha256::Digest, loom_render::BlasHandle> model_blas_;
    std::set<Sha256::Digest> requested_;
    std::vector<things::ModelForm> want_models_;
    std::vector<float> heights_;
    std::vector<loom_render::InstanceSpec> specs_;
    std::uint64_t land_number_ = 0, last_fp_ = 0;
    float terrain_cx_ = 0.0F, terrain_cz_ = 0.0F, terrain_ox_ = 0.0F, terrain_oz_ = 0.0F;
    bool terrain_ready_ = false, tlas_ready_ = false;
};

}  // namespace vw::client
