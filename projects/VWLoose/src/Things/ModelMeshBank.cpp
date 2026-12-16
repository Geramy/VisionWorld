#include <VWLoose/Things/ModelMeshBank.hpp>

#include <VWPhysics/Shapes/MeshBvhMaker.hpp>
#include <VWSchemas/models/ModelFile_generated.h>

#include <flatbuffers/verifier.h>

#include <algorithm>
#include <cstddef>

namespace vw::loose {
namespace {

constexpr float kInvPlace = 1.0F / 65535.0F;

[[nodiscard]] std::uint32_t compute_complexity(std::uint32_t verts, std::uint32_t tris,
                                               std::uint32_t phys_tris, std::uint32_t mats) {
    const std::uint64_t score = (static_cast<std::uint64_t>(tris) / 10U) +
                                (static_cast<std::uint64_t>(verts) / 20U) +
                                (static_cast<std::uint64_t>(phys_tris) / 40U) +
                                (static_cast<std::uint64_t>(mats) * 25U);
    return static_cast<std::uint32_t>(std::max<std::uint64_t>(score, 1U));
}

}  // namespace

std::shared_ptr<const ModelMeshEntry> ModelMeshBank::decode(ByteView model_file_bytes) {
    if (model_file_bytes.empty()) {
        return nullptr;
    }
    flatbuffers::Verifier verifier(reinterpret_cast<const std::uint8_t*>(model_file_bytes.data()),
                                   model_file_bytes.size());
    if (!verifier.VerifyBuffer<wire::ModelFile>()) {
        return nullptr;
    }
    const auto* file = flatbuffers::GetRoot<wire::ModelFile>(model_file_bytes.data());
    if (file == nullptr || file->levels() == nullptr || file->levels()->empty()) {
        return nullptr;
    }

    const auto* finest = file->levels()->Get(0);
    if (finest == nullptr || finest->points() == nullptr || finest->corners() == nullptr) {
        return nullptr;
    }
    const auto finest_verts = static_cast<std::uint32_t>(finest->points()->size());
    const auto finest_tris = static_cast<std::uint32_t>(finest->corners()->size() / 3U);
    const auto materials =
        file->materials() != nullptr ? static_cast<std::uint32_t>(file->materials()->size()) : 1U;

    // Pick the finest LOD that stays within the real-time physics triangle budget.
    const wire::ModelLevel* chosen = finest;
    for (const auto* level : *file->levels()) {
        if (level == nullptr || level->points() == nullptr || level->corners() == nullptr ||
            level->corners()->size() < 3U) {
            continue;
        }
        chosen = level;
        if (level->corners()->size() / 3U <= kMaxPhysicsTriangles) {
            break;
        }
    }
    if (chosen->corners()->size() < 3U || chosen->points()->empty()) {
        return nullptr;
    }

    auto entry = std::make_shared<ModelMeshEntry>();
    entry->points.reserve(chosen->points()->size());
    entry->uvs.reserve(chosen->points()->size());
    const auto* mats = file->materials();
    for (const auto* pt : *chosen->points()) {
        const auto& p = *pt->place();
        // Exact same unit-cube formula as Packed.metal: (place / 65535.0) - 0.5.
        entry->points.push_back({static_cast<float>(p[0]) * kInvPlace - 0.5F,
                                 static_cast<float>(p[1]) * kInvPlace - 0.5F,
                                 static_cast<float>(p[2]) * kInvPlace - 0.5F});
        const auto& uv = *pt->picture();
        float u = static_cast<float>(uv[0]) * kInvPlace, v = static_cast<float>(uv[1]) * kInvPlace;
        const std::uint32_t mi = pt->material() & 0xFFU;
        if (mats != nullptr && mi < mats->size()) {
            const auto* m = mats->Get(mi);
            u = (*m->picture_low())[0] + u * (*m->picture_size())[0];
            v = (*m->picture_low())[1] + v * (*m->picture_size())[1];
        }
        entry->uvs.push_back({u, v});
    }
    const std::size_t raw_tris = chosen->corners()->size() / 3U;
    const std::size_t tri_count = std::min(raw_tris, physics::MeshBvhMaker::kMaxTriangles);
    entry->indices.reserve(tri_count * 3U);
    for (std::size_t i = 0; i < tri_count * 3U; ++i) {
        entry->indices.push_back(chosen->corners()->Get(static_cast<flatbuffers::uoffset_t>(i)));
    }
    if (mats != nullptr && !mats->empty()) {
        entry->tri_colors.reserve(tri_count);
        for (std::size_t t = 0; t < tri_count; ++t) {
            const auto* p0 = chosen->points()->Get(entry->indices[t * 3U]);
            const auto* m = mats->Get(std::min<std::uint32_t>(p0->material() & 0xFFU, mats->size() - 1U));
            const std::uint32_t dye = p0->dye();
            const float dr = static_cast<float>(dye & 0xFFU) / 255.0F, dg = static_cast<float>((dye >> 8U) & 0xFFU) / 255.0F,
                        db = static_cast<float>((dye >> 16U) & 0xFFU) / 255.0F;
            const auto pm = static_cast<std::uint32_t>(std::clamp(0.04F + 0.66F * m->metal(), 0.0F, 1.0F) * 255.0F + 0.5F);
            const auto pr = static_cast<std::uint32_t>(std::clamp(m->roughness(), 0.0F, 1.0F) * 255.0F + 0.5F);
            entry->tri_colors.push_back({(*m->tint())[0] * dr, (*m->tint())[1] * dg, (*m->tint())[2] * db, static_cast<float>((pm << 8U) | pr)});
        }
    }
    const auto* vparts = chosen->vertex_parts();
    if (vparts != nullptr && vparts->size() == chosen->points()->size()) {
        entry->tri_parts.reserve(tri_count);
        for (std::size_t t = 0; t < tri_count; ++t) {
            const auto i0 = entry->indices[t * 3U];
            entry->tri_parts.push_back(i0 < vparts->size() ? static_cast<std::uint32_t>(vparts->Get(i0)) : 0U);
        }
    }
    if (file->parts() != nullptr) {
        entry->parts.reserve(file->parts()->size());
        for (const auto* p : *file->parts()) {
            if (p == nullptr || p->name() == nullptr) { continue; }
            physics::Real3 piv{};
            if (p->pivot() != nullptr && p->pivot()->size() == 3U) {
                piv = {p->pivot()->Get(0), p->pivot()->Get(1), p->pivot()->Get(2)};
            }
            entry->parts.push_back({p->name()->str(), piv});
        }
    }
    if (file->animations() != nullptr) {
        for (const auto* anim : *file->animations()) {
            if (anim == nullptr || anim->name() == nullptr || anim->tracks() == nullptr) { continue; }
            ModelAnimClip clip;
            clip.name = anim->name()->str();
            clip.duration = anim->duration();
            for (const auto* tr : *anim->tracks()) {
                if (tr == nullptr || tr->times() == nullptr || tr->times()->empty()) { continue; }
                ModelAnimTrackInfo ti;
                ti.part = tr->part();
                ti.times.assign(tr->times()->begin(), tr->times()->end());
                if (tr->translations() != nullptr && tr->translations()->size() == ti.times.size() * 3U) {
                    ti.translations.reserve(ti.times.size());
                    for (std::size_t k = 0; k < ti.times.size(); ++k) {
                        const auto o = static_cast<flatbuffers::uoffset_t>(k * 3U);
                        ti.translations.push_back({tr->translations()->Get(o),
                                                   tr->translations()->Get(o + 1U),
                                                   tr->translations()->Get(o + 2U)});
                    }
                }
                if (tr->rotations() != nullptr && tr->rotations()->size() == ti.times.size() * 4U) {
                    ti.rotations.reserve(ti.times.size());
                    for (std::size_t k = 0; k < ti.times.size(); ++k) {
                        const auto o = static_cast<flatbuffers::uoffset_t>(k * 4U);
                        ti.rotations.push_back({tr->rotations()->Get(o), tr->rotations()->Get(o + 1U),
                                                tr->rotations()->Get(o + 2U), tr->rotations()->Get(o + 3U)});
                    }
                }
                clip.tracks.push_back(std::move(ti));
            }
            if (!clip.tracks.empty()) {
                entry->animations.push_back(std::move(clip));
            }
        }
    }
    if (physics::MeshBvhMaker::build(entry->points, entry->indices, entry->nodes, entry->triangles,
                                     entry->header, entry->tri_parts) != physics::Refusal::None) {
        return nullptr;
    }
    entry->stats = {
        .vertices = finest_verts,
        .triangles = finest_tris,
        .physics_triangles = entry->header.tri_count,
        .materials = materials,
        .complexity = compute_complexity(finest_verts, finest_tris, entry->header.tri_count,
                                         materials),
    };
    return entry;
}

std::shared_ptr<const ModelMeshEntry> ModelMeshBank::put(const Sha256::Digest& file,
                                                         ByteView model_file_bytes) {
    {
        const std::scoped_lock lock{mutex_};
        if (const auto it = entries_.find(file); it != entries_.end()) {
            return it->second;
        }
    }
    auto entry = decode(model_file_bytes);
    if (!entry) {
        return nullptr;
    }
    {
        const std::scoped_lock lock{mutex_};
        auto [it, inserted] = entries_.try_emplace(file, entry);
        misses_.erase(file);
        if (inserted) {
            revision_.fetch_add(1U, std::memory_order_release);
        }
        return it->second;
    }
}

std::shared_ptr<const ModelMeshEntry> ModelMeshBank::peek(const Sha256::Digest& file) const {
    const std::scoped_lock lock{mutex_};
    const auto it = entries_.find(file);
    return it != entries_.end() ? it->second : nullptr;
}

std::shared_ptr<const ModelMeshEntry> ModelMeshBank::find(const Sha256::Digest& file) {
    {
        const std::scoped_lock lock{mutex_};
        if (const auto it = entries_.find(file); it != entries_.end()) {
            return it->second;
        }
        if (!loader_ || misses_.contains(file)) {
            return nullptr;
        }
    }
    const auto bytes = loader_(file);
    if (!bytes) {
        return nullptr;
    }
    auto entry = decode(*bytes);
    const std::scoped_lock lock{mutex_};
    if (!entry) {
        misses_.emplace(file, true);
        return nullptr;
    }
    auto [it, inserted] = entries_.try_emplace(file, std::move(entry));
    if (inserted) {
        revision_.fetch_add(1U, std::memory_order_release);
    }
    return it->second;
}

ModelMeshStats ModelMeshBank::stats_for_primitive(things::Shape shape) {
    const auto* facts = things::facts_of(shape);
    const std::uint32_t tris = facts != nullptr ? facts->triangles : 12U;
    std::uint32_t verts = 8U;
    switch (shape) {
        case things::Shape::Box: verts = 8U; break;
        case things::Shape::Ball: verts = 162U; break;
        case things::Shape::Cylinder: verts = 50U; break;
        case things::Shape::Cone: verts = 26U; break;
        case things::Shape::Ramp: verts = 6U; break;
    }
    return {.vertices = verts,
            .triangles = tris,
            .physics_triangles = tris,
            .materials = 1U,
            .complexity = compute_complexity(verts, tris, tris, 1U)};
}

}  // namespace vw::loose
