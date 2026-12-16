#pragma once

#include <VWLoomRender/Scene/LoomScenePool.hpp>
#include <VWLoomRender/Scene/LoomSceneTypes.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <thread>
#include <vector>

namespace vw::desktop {

/// Portable multi-threaded CPU fallback over `VWLoomRender`'s exact `LoomScenePool` SAH BVH & terrain.
/// Used automatically when no Loom GPU backend (`AmdChip` / `MetalChip`) is present (e.g. Windows/CI).
class LoomSoftwareRenderer {
public:
    using BlasHandle = loom_render::BlasHandle;
    using InstanceSpec = loom_render::InstanceSpec;
    using RenderCamera = loom_render::RenderCamera;

    [[nodiscard]] BlasHandle add_model(const scan::Model& m, bool keep_origin = true) {
        return pool_.add_model(m, keep_origin);
    }
    [[nodiscard]] BlasHandle add_primitive(things::Shape shape,
                                           loom_render::TriColor color = {0.65F, 0.68F, 0.72F, 0.25F}) {
        return pool_.add_primitive(shape, color);
    }
    void set_instances(std::span<const InstanceSpec> specs) { pool_.set_instances(specs, {0.0F, 0.0F, 0.0F}, {0.5F, 0.7F, 0.5F}, 0.0F); }
    void set_terrain_grid(std::span<const float> heights, std::int32_t side) { pool_.set_terrain_grid(heights, side); }

    [[nodiscard]] bool render(const RenderCamera& cam) {
        if (cam.width <= 0 || cam.height <= 0) { return false; }
        const auto w = static_cast<std::size_t>(cam.width);
        const auto h = static_cast<std::size_t>(cam.height);
        pixels_.resize(w * h);

        const unsigned hw = std::max(1U, std::min(16U, std::thread::hardware_concurrency()));
        std::vector<std::thread> workers;
        workers.reserve(hw > 1U ? hw - 1U : 0U);
        auto run_rows = [&](std::size_t y0, std::size_t y1) {
            for (std::size_t y = y0; y < y1; ++y) {
                for (std::size_t x = 0U; x < w; ++x) {
                    pixels_[y * w + x] = trace_pixel(cam, static_cast<int>(x), static_cast<int>(y));
                }
            }
        };
        const std::size_t chunk = (h + hw - 1U) / hw;
        for (unsigned t = 1U; t < hw; ++t) {
            const std::size_t y0 = t * chunk;
            const std::size_t y1 = std::min(h, y0 + chunk);
            if (y0 < y1) { workers.emplace_back(run_rows, y0, y1); }
        }
        run_rows(0U, std::min(h, chunk));
        for (auto& th : workers) { th.join(); }
        return true;
    }

    [[nodiscard]] const std::uint32_t* pixels() const { return pixels_.data(); }

private:
    struct Vec3 { float x, y, z; };

    static Vec3 norm3(Vec3 v) {
        const float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        return l > 1.0e-7F ? Vec3{v.x / l, v.y / l, v.z / l} : Vec3{0.0F, 1.0F, 0.0F};
    }
    static float dot3(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
    static float clamp01(float v) { return std::clamp(v, 0.0F, 1.0F); }

    [[nodiscard]] bool sample_terrain(float wx, float wz, const RenderCamera& cam, float& out_h) const {
        if (pool_.terrain_side <= 1 || pool_.terrain.empty()) { return false; }
        const float gx = (wx - cam.terrain_origin[0]) * cam.terrain_origin[3];
        const float gz = (wz - cam.terrain_origin[1]) * cam.terrain_origin[3];
        const float lim = static_cast<float>(pool_.terrain_side - 1);
        if (gx < 0.0F || gz < 0.0F || gx >= lim || gz >= lim) { return false; }
        const int x0 = static_cast<int>(gx), z0 = static_cast<int>(gz);
        const float fx = gx - static_cast<float>(x0), fz = gz - static_cast<float>(z0);
        const int s = pool_.terrain_side;
        const auto idx = static_cast<std::size_t>(z0 * s + x0);
        const float h00 = pool_.terrain[idx], h10 = pool_.terrain[idx + 1U];
        const float h01 = pool_.terrain[idx + static_cast<std::size_t>(s)];
        const float h11 = pool_.terrain[idx + static_cast<std::size_t>(s) + 1U];
        out_h = (h00 * (1.0F - fx) + h10 * fx) * (1.0F - fz) + (h01 * (1.0F - fx) + h11 * fx) * fz;
        return true;
    }

    [[nodiscard]] bool hit_scene(Vec3 ro, Vec3 rd, float max_t, float& best_t, Vec3& out_n,
                                 std::array<float, 3>& out_col, bool any_hit) const {
        best_t = max_t;
        bool hit = false;
        const Vec3 inv{std::fabs(rd.x) > 1.0e-7F ? 1.0F / rd.x : 1.0e7F,
                       std::fabs(rd.y) > 1.0e-7F ? 1.0F / rd.y : 1.0e7F,
                       std::fabs(rd.z) > 1.0e-7F ? 1.0F / rd.z : 1.0e7F};
        for (std::size_t i = 0U; i < pool_.instances.size(); ++i) {
            const auto& ab = pool_.inst_aabbs[i];
            float t0 = 0.001F, t1 = best_t;
            for (int a = 0; a < 3; ++a) {
                const float lo = (&ab.lo_flags[0])[a], hi = (&ab.hi_id[0])[a];
                const float o = a == 0 ? ro.x : (a == 1 ? ro.y : ro.z);
                const float iv = a == 0 ? inv.x : (a == 1 ? inv.y : inv.z);
                float a0 = (lo - o) * iv, a1 = (hi - o) * iv;
                if (a0 > a1) { std::swap(a0, a1); }
                t0 = std::max(t0, a0); t1 = std::min(t1, a1);
            }
            if (t0 > t1) { continue; }
            const auto& ins = pool_.instances[i];
            const Vec3 lo{ins.inv_row0[0] * ro.x + ins.inv_row0[1] * ro.y + ins.inv_row0[2] * ro.z + ins.inv_row0[3],
                          ins.inv_row1[0] * ro.x + ins.inv_row1[1] * ro.y + ins.inv_row1[2] * ro.z + ins.inv_row1[3],
                          ins.inv_row2[0] * ro.x + ins.inv_row2[1] * ro.y + ins.inv_row2[2] * ro.z + ins.inv_row2[3]};
            const Vec3 ld{ins.inv_row0[0] * rd.x + ins.inv_row0[1] * rd.y + ins.inv_row0[2] * rd.z,
                          ins.inv_row1[0] * rd.x + ins.inv_row1[1] * rd.y + ins.inv_row1[2] * rd.z,
                          ins.inv_row2[0] * rd.x + ins.inv_row2[1] * rd.y + ins.inv_row2[2] * rd.z};
            float ht = best_t;
            Vec3 ln{0.0F, 1.0F, 0.0F};
            bool got = false;
            if ((ins.flags & loom_render::LoomPrimitives::kFlagSmoothBall) != 0) {
                const float a = dot3(ld, ld), b = dot3(lo, ld), c = dot3(lo, lo) - 0.25F;
                const float disc = b * b - a * c;
                if (disc >= 0.0F) {
                    const float sq = std::sqrt(disc);
                    float t = (-b - sq) / a;
                    if (t <= 0.001F) { t = (-b + sq) / a; }
                    if (t > 0.001F && t < ht) {
                        ht = t; ln = {lo.x + ld.x * t, lo.y + ld.y * t, lo.z + ld.z * t}; got = true;
                    }
                }
            } else {
                float bt0 = 0.001F, bt1 = ht;
                int hit_ax = 0; float hit_sgn = 1.0F;
                for (int a = 0; a < 3; ++a) {
                    const float d = a == 0 ? ld.x : (a == 1 ? ld.y : ld.z);
                    const float o = a == 0 ? lo.x : (a == 1 ? lo.y : lo.z);
                    if (std::fabs(d) < 1.0e-7F) { if (std::fabs(o) > 0.5F) { bt0 = 1.0F; bt1 = 0.0F; break; } continue; }
                    float s0 = (-0.5F - o) / d, s1 = (0.5F - o) / d, sg = -1.0F;
                    if (s0 > s1) { std::swap(s0, s1); sg = 1.0F; }
                    if (s0 > bt0) { bt0 = s0; hit_ax = a; hit_sgn = sg; }
                    bt1 = std::min(bt1, s1);
                }
                if (bt0 <= bt1 && bt0 > 0.001F && bt0 < ht) {
                    ht = bt0; ln = {hit_ax == 0 ? hit_sgn : 0.0F, hit_ax == 1 ? hit_sgn : 0.0F, hit_ax == 2 ? hit_sgn : 0.0F}; got = true;
                }
            }
            if (!got) { continue; }
            best_t = ht; hit = true;
            if (any_hit) { return true; }
            out_n = norm3({ins.rot_row0[0] * ln.x + ins.rot_row0[1] * ln.y + ins.rot_row0[2] * ln.z,
                           ins.rot_row1[0] * ln.x + ins.rot_row1[1] * ln.y + ins.rot_row1[2] * ln.z,
                           ins.rot_row2[0] * ln.x + ins.rot_row2[1] * ln.y + ins.rot_row2[2] * ln.z});
            if (dot3(out_n, rd) > 0.0F) { out_n = {-out_n.x, -out_n.y, -out_n.z}; }
            out_col = {ins.override_color[0], ins.override_color[1], ins.override_color[2]};
        }
        return hit;
    }

    [[nodiscard]] std::uint32_t trace_pixel(const RenderCamera& cam, int px, int py) const {
        const float u = (static_cast<float>(px) + 0.5F) / static_cast<float>(cam.width);
        const float v = (static_cast<float>(py) + 0.5F) / static_cast<float>(cam.height);
        const float sx = (u * 2.0F - 1.0F) * cam.right[3] * cam.pos[3];
        const float sy = (1.0F - v * 2.0F) * cam.pos[3];
        const Vec3 ro{cam.pos[0], cam.pos[1], cam.pos[2]};
        const Vec3 rd = norm3({cam.fwd[0] + cam.right[0] * sx + cam.up[0] * sy,
                               cam.fwd[1] + cam.right[1] * sx + cam.up[1] * sy,
                               cam.fwd[2] + cam.right[2] * sx + cam.up[2] * sy});
        const Vec3 sun = norm3({cam.sun[0], cam.sun[1], cam.sun[2]});
        const float fog_d = std::max(1.0F, cam.sky_horizon[3]);

        float best_t = fog_d;
        Vec3 hit_n{0.0F, 1.0F, 0.0F};
        std::array<float, 3> alb{0.0F, 0.0F, 0.0F};
        bool hit_obj = hit_scene(ro, rd, fog_d, best_t, hit_n, alb, false);

        // Terrain raymarch (2m grid-matched)
        float t_terr = best_t;
        bool hit_terr = false;
        if (pool_.terrain_side > 1 && rd.y < 0.35F) {
            float prev_t = 0.1F;
            for (int i = 0; i < 36 && prev_t < best_t; ++i) {
                const float ct = std::min(best_t, prev_t + std::max(2.0F, prev_t * 0.08F));
                float h = 0.0F;
                if (sample_terrain(ro.x + rd.x * ct, ro.z + rd.z * ct, cam, h) && ro.y + rd.y * ct <= h) {
                    float lo = prev_t, hi = ct;
                    for (int b = 0; b < 4; ++b) {
                        const float m = 0.5F * (lo + hi);
                        float mh = 0.0F;
                        if (sample_terrain(ro.x + rd.x * m, ro.z + rd.z * m, cam, mh) && ro.y + rd.y * m <= mh) { hi = m; } else { lo = m; }
                    }
                    t_terr = hi; hit_terr = true; break;
                }
                prev_t = ct;
            }
        }
        const float t_sea = rd.y < -1.0e-5F ? (cam.up[3] - ro.y) / rd.y : fog_d;
        const bool sea_ok = rd.y < -1.0e-5F && t_sea > 0.01F && t_sea < fog_d;

        std::array<float, 3> col{};
        const bool use_obj = hit_obj && (!hit_terr || best_t <= t_terr + 0.015F) && (!sea_ok || best_t <= t_sea + 0.015F);
        const bool use_sea = !use_obj && sea_ok && (!hit_terr || t_sea < t_terr);
        const bool use_terr = !use_obj && !use_sea && hit_terr;
        if (use_obj || use_terr || use_sea) {
            const float th = use_obj ? best_t : (use_sea ? t_sea : t_terr);
            const Vec3 hp{ro.x + rd.x * th, ro.y + rd.y * th, ro.z + rd.z * th};
            if (use_terr) {
                float hx0 = hp.y, hx1 = hp.y, hz0 = hp.y, hz1 = hp.y;
                (void)sample_terrain(hp.x - 1.5F, hp.z, cam, hx0); (void)sample_terrain(hp.x + 1.5F, hp.z, cam, hx1);
                (void)sample_terrain(hp.x, hp.z - 1.5F, cam, hz0); (void)sample_terrain(hp.x, hp.z + 1.5F, cam, hz1);
                hit_n = norm3({hx0 - hx1, 3.0F, hz0 - hz1});
                const float rock = clamp01((0.86F - hit_n.y) * 5.0F);
                alb = {0.26F * (1.0F - rock) + 0.34F * rock, 0.44F * (1.0F - rock) + 0.34F * rock, 0.17F * (1.0F - rock) + 0.36F * rock};
            } else if (use_sea) { hit_n = {0.0F, 1.0F, 0.0F}; alb = {0.07F, 0.25F, 0.44F}; }
            const float ndl = std::max(0.0F, dot3(hit_n, sun));
            float vis = 1.0F;
            if (ndl > 0.02F && th < 110.0F) {
                float st = 0.0F; Vec3 sn{}; std::array<float, 3> sc{};
                if (hit_scene({hp.x + hit_n.x * 0.04F, hp.y + hit_n.y * 0.04F, hp.z + hit_n.z * 0.04F}, sun, 90.0F, st, sn, sc, true)) { vis = 0.25F; }
            }
            const float fog = clamp01(th / fog_d);
            const float ff = fog * fog;
            for (int c = 0; c < 3; ++c) {
                const float lit = alb[static_cast<std::size_t>(c)] * (0.30F + 0.85F * ndl * vis);
                col[static_cast<std::size_t>(c)] = lit * (1.0F - ff) + cam.sky_horizon[static_cast<std::size_t>(c)] * ff;
            }
        } else {
            const float t = clamp01(rd.y * 1.6F);
            const float cl = rd.y > 0.06F ? clamp01((std::sin((ro.x + rd.x / rd.y * 120.0F) * 0.012F) *
                                                     std::cos((ro.z + rd.z / rd.y * 120.0F) * 0.012F) - 0.15F) * 1.4F) *
                                            clamp01(rd.y * 4.0F) * 0.45F : 0.0F;
            for (int c = 0; c < 3; ++c) {
                const float sky = cam.sky_horizon[static_cast<std::size_t>(c)] * (1.0F - t) +
                                  cam.sky_zenith[static_cast<std::size_t>(c)] * t;
                col[static_cast<std::size_t>(c)] = sky * (1.0F - cl) + 0.96F * cl;
            }
        }
        const auto enc = [](float x) -> std::uint32_t {
            return static_cast<std::uint32_t>(clamp01(std::sqrt(clamp01(x))) * 255.0F + 0.5F);
        };
        return enc(col[0]) | (enc(col[1]) << 8U) | (enc(col[2]) << 16U) | 0xFF00'0000U;
    }
    loom_render::LoomScenePool pool_;
    std::vector<std::uint32_t> pixels_;
};
}  // namespace vw::desktop
