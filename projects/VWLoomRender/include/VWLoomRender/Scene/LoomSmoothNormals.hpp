#pragma once

#include <VWLoomRender/Scene/LoomSceneTypes.hpp>
#include <VWPhysics/Core/Real3.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <unordered_map>
#include <vector>

namespace vw::loom_render {

/// Computes crease-angle area-weighted smooth vertex normals for triangle meshes and packs
/// them into 32-bit octahedral codes (`2 x snorm16`) stored inside `TriUv`.
class LoomSmoothNormals {
public:
    static constexpr float kCreaseCos = 0.55F;  // ~56.6 deg: smooth curves, sharp 90 deg seams

    struct PackedTri {
        std::uint32_t n0 = 0U;
        std::uint32_t n1 = 0U;
        std::uint32_t n2 = 0U;
        std::uint32_t flags = 0U;
    };

    [[nodiscard]] static std::uint32_t pack_oct(float nx, float ny, float nz) {
        const float l1 = std::fabs(nx) + std::fabs(ny) + std::fabs(nz);
        float ox = l1 > 1.0e-7F ? (nx / l1) : 0.0F;
        float oy = l1 > 1.0e-7F ? (ny / l1) : 1.0F;
        if (nz < 0.0F) {
            const float tx = (1.0F - std::fabs(oy)) * (ox >= 0.0F ? 1.0F : -1.0F);
            const float ty = (1.0F - std::fabs(ox)) * (oy >= 0.0F ? 1.0F : -1.0F);
            ox = tx;
            oy = ty;
        }
        const auto q = [](float v) -> std::uint16_t {
            return static_cast<std::uint16_t>(std::lround(std::clamp(v * 0.5F + 0.5F, 0.0F, 1.0F) * 65535.0F));
        };
        return static_cast<std::uint32_t>(q(ox)) | (static_cast<std::uint32_t>(q(oy)) << 16U);
    }

    [[nodiscard]] static std::vector<PackedTri> compute(std::span<const physics::Real3> pts,
                                                        std::span<const std::uint32_t> indices) {
        const std::size_t tc = indices.size() / 3U;
        std::vector<PackedTri> out(tc);
        if (tc == 0U || pts.empty()) { return out; }

        struct Key {
            std::int32_t x, y, z;
            bool operator==(const Key& o) const = default;
        };
        struct KeyHash {
            std::size_t operator()(const Key& k) const noexcept {
                std::size_t h = static_cast<std::uint32_t>(k.x) * 73856093U;
                h ^= static_cast<std::uint32_t>(k.y) * 19349663U;
                h ^= static_cast<std::uint32_t>(k.z) * 83492791U;
                return h;
            }
        };
        auto weld_key = [](const physics::Real3& p) -> Key {
            return {static_cast<std::int32_t>(std::lround(p.x * 2000.0F)),
                    static_cast<std::int32_t>(std::lround(p.y * 2000.0F)),
                    static_cast<std::int32_t>(std::lround(p.z * 2000.0F))};
        };

        std::vector<physics::Real3> fnorm(tc), unorm(tc);
        std::unordered_map<Key, std::vector<std::uint32_t>, KeyHash> adj;
        adj.reserve(pts.size());
        for (std::size_t t = 0U; t < tc; ++t) {
            const std::uint32_t i0 = indices[t * 3U], i1 = indices[t * 3U + 1U], i2 = indices[t * 3U + 2U];
            if (i0 >= pts.size() || i1 >= pts.size() || i2 >= pts.size()) { continue; }
            const auto e1 = pts[i1] - pts[i0], e2 = pts[i2] - pts[i0];
            const physics::Real3 fn{e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x};
            const float len = std::sqrt(fn.x * fn.x + fn.y * fn.y + fn.z * fn.z);
            if (len <= 1.0e-12F) { continue; }
            fnorm[t] = fn;
            unorm[t] = {fn.x / len, fn.y / len, fn.z / len};
            const auto ti = static_cast<std::uint32_t>(t);
            adj[weld_key(pts[i0])].push_back(ti);
            adj[weld_key(pts[i1])].push_back(ti);
            adj[weld_key(pts[i2])].push_back(ti);
        }

        for (std::size_t t = 0U; t < tc; ++t) {
            const auto& u = unorm[t];
            if (u.x == 0.0F && u.y == 0.0F && u.z == 0.0F) { continue; }
            std::array<std::uint32_t, 3> pk{};
            bool differs = false;
            for (std::size_t c = 0U; c < 3U; ++c) {
                const auto& p = pts[indices[t * 3U + c]];
                physics::Real3 sum{fnorm[t].x, fnorm[t].y, fnorm[t].z};
                if (const auto it = adj.find(weld_key(p)); it != adj.end()) {
                    for (const std::uint32_t nb : it->second) {
                        if (nb == t) { continue; }
                        const auto& nu = unorm[nb];
                        if (u.x * nu.x + u.y * nu.y + u.z * nu.z >= kCreaseCos) {
                            sum = {sum.x + fnorm[nb].x, sum.y + fnorm[nb].y, sum.z + fnorm[nb].z};
                        }
                    }
                }
                const float sl = std::sqrt(sum.x * sum.x + sum.y * sum.y + sum.z * sum.z);
                const physics::Real3 vn = sl > 1.0e-12F ? physics::Real3{sum.x / sl, sum.y / sl, sum.z / sl} : u;
                if (u.x * vn.x + u.y * vn.y + u.z * vn.z < 0.9998F) { differs = true; }
                pk[c] = pack_oct(vn.x, vn.y, vn.z);
            }
            if (differs) { out[t] = {pk[0], pk[1], pk[2], 1U}; }
        }
        return out;
    }
};

}  // namespace vw::loom_render
