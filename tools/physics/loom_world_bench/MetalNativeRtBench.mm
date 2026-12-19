#include "MetalNativeRtBench.hpp"

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace vw::loom_render {
namespace {

static const char* const kNativeMetalRtSource = R"METAL(
#include <metal_stdlib>
#include <metal_raytracing>
using namespace metal;
using namespace metal::raytracing;

struct Cam {
    int width, height, tlas_count, terrain_side;
    float4 pos, right, up, fwd, sun, terrain_origin, sky_horizon, sky_zenith, terrain_bounds;
    int shadow_tlas_offset, shadow_tlas_count, inst_count, render_flags;
    int pixel_offset, tiles_x, tiles_y, quant_ready;
    float4 q_origin, q_scale, q_sh_origin, q_sh_scale, sh_right, sh_up, sh_fwd;
    int shadow_side;
    uint cloud_seed;
    int cloud_side, ground_tex_size;
    float4 cloud_pattern, cloud_params, ground_params;
};

struct CloudBake { int side; uint seed; float cover, change; float4 sun_dir, pad; };
struct Tri { float4 a, e1, e2, normal; };
struct Inst {
    float4 inv0, inv1, inv2, rot0, rot1, rot2;
    int blas_off, blas_cnt, tri_base;
    uint flags;
    float4 override_color;
};
struct TriUv { float u0, v0, du1, dv1, du2, dv2; int tex_off, tex_side; uint n0, n1, n2, smooth_flags; };
inline float3 unpack_oct_n(uint pk) {
    float2 o = float2(float(pk & 65535u), float(pk >> 16u)) * (2.0f / 65535.0f) - 1.0f;
    float nz = 1.0f - abs(o.x) - abs(o.y), t = max(-nz, 0.0f);
    return normalize(float3(o.x + (o.x >= 0.0f ? -t : t), o.y + (o.y >= 0.0f ? -t : t), nz));
}

inline float hash2(float2 cell) {
    float3 m = fract(cell.xyx * 0.1031f);
    m += dot(m, m.yzx + 33.33f);
    return fract((m.x + m.y) * m.z);
}

inline float rep_noise2(float2 pt, float per) {
    float2 c = floor(pt), t = smoothstep(0.0f, 1.0f, pt - c);
    float2 lo = c - per * floor(c / per);
    float2 hi = select(lo + 1.0f, float2(0.0f), lo + 1.0f >= per);
    return mix(mix(hash2(lo), hash2(float2(hi.x, lo.y)), t.x),
               mix(hash2(float2(lo.x, hi.y)), hash2(hi), t.x), t.y);
}

inline float cell_val3(uint3 c, uint seed) {
    uint m = c.x * 0x8DA6B343u ^ c.y * 0xD8163841u ^ c.z * 0xCB1AB31Fu ^ seed * 0x9E3779B9u;
    m = (m ^ (m >> 15)) * 0x2C1B3C6Du;
    m = (m ^ (m >> 12)) * 0x297A2D39u;
    return float((m ^ (m >> 15)) >> 8) / 16777216.0f;
}

inline float rep_noise3(float3 pt, uint3 per, uint seed) {
    float3 w = floor(pt), p = pt - w, t = p * p * (3.0f - 2.0f * p);
    uint3 lo = uint3(w) % per, hi = (lo + 1u) % per;
    float4 v = mix(
        float4(cell_val3(uint3(lo.x, lo.y, lo.z), seed), cell_val3(uint3(hi.x, lo.y, lo.z), seed),
               cell_val3(uint3(lo.x, hi.y, lo.z), seed), cell_val3(uint3(hi.x, hi.y, lo.z), seed)),
        float4(cell_val3(uint3(lo.x, lo.y, hi.z), seed), cell_val3(uint3(hi.x, lo.y, hi.z), seed),
               cell_val3(uint3(lo.x, hi.y, hi.z), seed), cell_val3(uint3(hi.x, hi.y, hi.z), seed)), t.z);
    return mix(mix(v.x, v.y, t.x), mix(v.z, v.w, t.x), t.y);
}

inline float cloud_layer(float2 w, float chg, uint seed, uint layer, uint2 cells, float clear, int detail) {
    float sum = 0.0f, str = 0.5f;
    for (int i = 0; i < detail; ++i) {
        uint2 per = cells << uint(i);
        uint pace = uint(i + 1);
        sum += str * rep_noise3(float3(w * float2(per), chg * float(pace)),
                                uint3(per, 64u * pace), seed + layer * 31u + uint(i));
        str *= 0.5f;
    }
    return smoothstep(clear, clear + 0.17f, sum + str * 0.97f);
}

kernel void native_metal_rt_bake_clouds(constant CloudBake& cp [[buffer(0)]],
                                        texture2d<half, access::write> cmap [[texture(0)]],
                                        uint2 gid [[thread_position_in_grid]]) {
    if (int(gid.x) >= cp.side || int(gid.y) >= cp.side) return;
    if (cp.cover <= 0.0f) { cmap.write(half4(0.0h, 0.0h, 0.0h, 1.0h), gid); return; }
    float2 w = (float2(gid) + 0.5f) / float(cp.side) + 2.0f;
    float2 s_xz = cp.sun_dir.xz;
    float2 sw = w + s_xz * (rsqrt(max(dot(s_xz, s_xz), 1e-6f)) * (170.0f / 65536.0f));
    float chg = cp.change + 64.0f;
    float clear_lo = mix(0.78f, 0.22f, cp.cover);
    float clear_hi = mix(0.78f, 0.22f, cp.cover * 0.8f);
    float lo = cloud_layer(w, chg, cp.seed, 0u, uint2(64u, 64u), clear_lo, 6);
    float sh = cloud_layer(sw, chg, cp.seed, 0u, uint2(64u, 64u), clear_lo, 4);
    float hi = cloud_layer(w, chg, cp.seed, 1u, uint2(14u, 30u), clear_hi, 5);
    cmap.write(half4(half(lo), half(sh), half(hi), 1.0h), gid);
}

inline float3 sky_color(float3 d, float3 sun) {
    float3 c = mix(float3(0.62f, 0.74f, 0.84f), float3(0.10f, 0.27f, 0.58f), pow(saturate(d.y), 0.55f));
    float f = saturate(dot(d, sun));
    return c + float3(1.0f, 0.85f, 0.6f) * (pow(f, 12.0f) * 0.12f + smoothstep(0.9994f, 0.9998f, f) * 4.0f);
}

inline float3 daylight(float3 n, float3 sun, float sunlight) {
    return float3(1.15f, 1.0695f, 0.92f) * sunlight * saturate(dot(n, sun)) +
           float3(0.30f, 0.38f, 0.50f) * (0.5f + 0.5f * n.y);
}

inline float3 through_air(float3 col, float dist, float3 rd, float3 sun) {
    float behind = max(dist - 600.0f, 0.0f);
    float left = exp(-dist * 0.0004f - 0.9f * behind / (behind + 900.0f));
    float3 level_dir = normalize(float3(rd.x, 0.02f, rd.z));
    return mix(sky_color(level_dir, sun), col, left);
}

inline float3 eval_cloudy_sky(constant Cam& cam, texture2d<half, access::sample> cmap,
                              float3 ro, float3 rd, float3 sun) {
    float3 col = sky_color(rd, sun);
    float cov = cam.cloud_params.x > 0.0f ? cam.cloud_params.x : cam.terrain_bounds.z;
    if (rd.y <= 0.03f || cov <= 0.0f || cam.cloud_side <= 0) return col;
    constexpr sampler cs(address::repeat, filter::linear);
    float inv_per = cam.cloud_params.z > 0.0f ? cam.cloud_params.z : (1.0f / 65536.0f);
    float facing = saturate(dot(rd, sun));
    float high_shown = smoothstep(0.06f, 0.30f, rd.y) * 0.45f;
    if (high_shown > 0.0f) {
        float2 huv = (ro.xz + rd.xz * ((5200.0f - ro.y) / rd.y) + cam.cloud_pattern.zw) * inv_per;
        float streaks = float(cmap.sample(cs, huv, level(0.0f)).b);
        col = mix(col, float3(0.93f, 0.95f, 0.98f) + float3(1.0f, 0.85f, 0.6f) * pow(facing, 24.0f) * 0.4f, streaks * high_shown);
    }
    float2 luv = (ro.xz + rd.xz * ((1300.0f - ro.y) / rd.y) + cam.cloud_pattern.xy) * inv_per;
    half2 lo = cmap.sample(cs, luv, level(0.0f)).rg;
    if (lo.x > 0.0h) {
        float thick = float(lo.x), light = exp(-0.8f * float(lo.y) - 0.35f * thick);
        float3 cl = mix(float3(0.50f, 0.57f, 0.67f), float3(1.0f, 0.97f, 0.92f), light) +
                    float3(1.0f, 0.85f, 0.6f) * pow(facing, 16.0f) * 0.35f * light;
        col = mix(col, cl, smoothstep(0.03f, 0.16f, rd.y) * thick * 0.94f);
    }
    return col;
}

inline float3 sample_model_uv(device const TriUv* uvs, device const uint* atlas, int gtri, float2 bary) {
    TriUv tu = uvs[gtri];
    if (tu.tex_side <= 0) return float3(1.0f);
    float2 uv = fract(float2(tu.u0 + bary.x * tu.du1 + bary.y * tu.du2,
                             tu.v0 + bary.x * tu.dv1 + bary.y * tu.dv2));
    float fside = float(tu.tex_side);
    float2 tc = uv * fside - 0.5f + fside;
    int x0 = int(tc.x) % tu.tex_side, y0 = int(tc.y) % tu.tex_side;
    int x1 = (x0 + 1) % tu.tex_side, y1 = (y0 + 1) % tu.tex_side;
    float2 f = tc - floor(tc);
    auto unpack = [&](int i) {
        uint p = atlas[tu.tex_off + i];
        return float3(p & 255u, (p >> 8u) & 255u, (p >> 16u) & 255u) * (1.0f / 255.0f);
    };
    float3 s = mix(mix(unpack(y0 * tu.tex_side + x0), unpack(y0 * tu.tex_side + x1), f.x),
                   mix(unpack(y1 * tu.tex_side + x0), unpack(y1 * tu.tex_side + x1), f.x), f.y);
    return s * s;
}

inline float sample_h(device const float* t, int side, float gx, float gz) {
    float cx = clamp(gx, 0.0f, float(side - 2)), cz = clamp(gz, 0.0f, float(side - 2));
    int x0 = int(cx), z0 = int(cz), idx = z0 * side + x0;
    float fx = cx - float(x0), fz = cz - float(z0);
    return mix(mix(t[idx], t[idx + 1], fx), mix(t[idx + side], t[idx + side + 1], fx), fz);
}

inline bool trace_terr(device const float* t, int side, float4 torig, float4 tbounds,
                       float3 ro, float3 rd, float max_t, thread float& out_t, thread float3& out_n) {
    if (side <= 1 || max_t <= 0.01f) return false;
    float top_y = tbounds.y + 0.15f;
    if (ro.y > top_y && (ro.y + rd.y * max_t) > top_y) return false;
    float step = max_t * (1.0f / 40.0f), prev_t = 0.0f;
    for (int i = 1; i <= 40; ++i) {
        float ct = float(i) * step;
        float3 p = ro + rd * ct;
        float gx = (p.x - torig.x) * torig.w, gz = (p.z - torig.y) * torig.w;
        if (gx >= 0.0f && gz >= 0.0f && gx <= float(side - 1) && gz <= float(side - 1) && p.y <= sample_h(t, side, gx, gz)) {
            float lo = prev_t, hi = ct;
            for (int b = 0; b < 4; ++b) {
                float m = 0.5f * (lo + hi);
                float3 mp = ro + rd * m;
                if (mp.y <= sample_h(t, side, (mp.x - torig.x) * torig.w, (mp.z - torig.y) * torig.w)) hi = m; else lo = m;
            }
            out_t = hi;
            float3 hp = ro + rd * hi;
            float hgx = (hp.x - torig.x) * torig.w, hgz = (hp.z - torig.y) * torig.w;
            float hx = sample_h(t, side, hgx + 0.5f, hgz) - sample_h(t, side, hgx - 0.5f, hgz);
            float hz = sample_h(t, side, hgx, hgz + 0.5f) - sample_h(t, side, hgx, hgz - 0.5f);
            out_n = normalize(float3(-hx, torig.z, -hz));
            return true;
        }
        prev_t = ct;
    }
    return false;
}

kernel void native_metal_rt_shade(
    constant Cam& cam [[buffer(0)]],
    instance_acceleration_structure tlas [[buffer(1)]],
    device const Inst* insts [[buffer(2)]],
    device const Tri* tris [[buffer(3)]],
    device const float4* colors [[buffer(4)]],
    device const float* terrain [[buffer(5)]],
    device uint* pixels [[buffer(6)]],
    constant uint& do_rt_shadow [[buffer(7)]],
    device const TriUv* tri_uvs [[buffer(8)]],
    device const uint* model_atlas [[buffer(9)]],
    texture2d<half, access::sample> cmap [[texture(0)]],
    uint2 gid [[thread_position_in_grid]]) {
    if (int(gid.x) >= cam.width || int(gid.y) >= cam.height) return;
    float ndcx = (float(gid.x) + 0.5f) * cam.fwd.w * 2.0f - 1.0f;
    float ndcy = 1.0f - (float(gid.y) + 0.5f) * cam.terrain_bounds.w * 2.0f;
    float3 ro = cam.pos.xyz, sun = cam.sun.xyz;
    float3 rd = normalize(cam.fwd.xyz + cam.right.xyz * (ndcx * cam.right.w * cam.pos.w) +
                          cam.up.xyz * (ndcy * cam.pos.w));
    float fog_d = cam.sky_horizon.w;
    bool sea_ok = (rd.y < -1e-5f);
    float t_sea = sea_ok ? (cam.up.w - ro.y) / rd.y : fog_d;
    sea_ok = sea_ok && (t_sea > 0.01f) && (t_sea < fog_d);
    float rt_cap = sea_ok ? (t_sea + 0.015f) : fog_d;

    intersector<triangle_data, instancing> itor;
    itor.assume_geometry_type(geometry_type::triangle);
    itor.force_opacity(forced_opacity::opaque);
    itor.accept_any_intersection(false);
    auto res = itor.intersect(ray(ro, rd, 0.001f, rt_cap), tlas, 1u);
    bool r_did = (res.type != intersection_type::none);
    float r_dist = r_did ? res.distance : rt_cap;

    float tt = r_did ? (r_dist + 0.5f) : (sea_ok ? t_sea : fog_d);
    float3 tn = float3(0, 1, 0);
    bool th = trace_terr(terrain, cam.terrain_side, cam.terrain_origin, cam.terrain_bounds,
                         ro, rd, tt, tt, tn);
    bool use_mesh = r_did && !(th && (tt + 0.015f < r_dist));
    bool use_sea = !use_mesh && sea_ok && (!th || t_sea < tt);
    bool use_terr = !use_mesh && !use_sea && th;

    float3 col;
    if (use_mesh || use_terr || use_sea) {
        float t_hit = use_mesh ? r_dist : (use_sea ? t_sea : tt);
        float3 sp = ro + rd * t_hit;
        float3 n = use_sea ? float3(0, 1, 0) : tn;
        int gtri = 0; Inst ins{};
        if (use_mesh) {
            ins = insts[res.instance_id];
            gtri = ins.tri_base + int(res.primitive_id);
            float3 ln = tris[gtri].normal.xyz;
            if ((ins.flags & 30u) != 0u) {
                float3 lp = float3(dot(ins.inv0.xyz, sp) + ins.inv0.w,
                                   dot(ins.inv1.xyz, sp) + ins.inv1.w, dot(ins.inv2.xyz, sp) + ins.inv2.w);
                if ((ins.flags & 2u) != 0u) ln = lp;
                else if ((ins.flags & 4u) != 0u) ln = abs(lp.y) > 0.495f ? float3(0, lp.y > 0 ? 1 : -1, 0) : float3(lp.x, 0, lp.z);
                else if ((ins.flags & 8u) != 0u) ln = lp.y < -0.495f ? float3(0, -1, 0) : float3(lp.x, 0.5f * length(lp.xz), lp.z);
                else ln = max(abs(lp) - 0.46f, 0.0f) * select(float3(-1.0f), float3(1.0f), lp >= 0.0f);
            } else if (tri_uvs[gtri].smooth_flags != 0u) {
                TriUv tu = tri_uvs[gtri];
                float2 b = res.triangle_barycentric_coord;
                ln = normalize(unpack_oct_n(tu.n0) * saturate(1.0f - b.x - b.y) + unpack_oct_n(tu.n1) * b.x + unpack_oct_n(tu.n2) * b.y);
            }
            n = normalize(float3(dot(ins.rot0.xyz, ln), dot(ins.rot1.xyz, ln), dot(ins.rot2.xyz, ln)));
            if (dot(n, rd) > 0.0f) n = -n;
        }
        float vis = 1.0f;
        if (do_rt_shadow != 0u && dot(n, sun) > 0.01f && t_hit < (use_mesh ? 110.0f : 95.0f)) {
            intersector<triangle_data, instancing> sitor;
            sitor.assume_geometry_type(geometry_type::triangle);
            sitor.force_opacity(forced_opacity::opaque);
            sitor.accept_any_intersection(true);
            if (sitor.intersect(ray(sp + n * 0.02f, sun, 0.01f, 120.0f), tlas, 2u).type != intersection_type::none) vis = 0.0f;
        }
        float cov = cam.cloud_params.x > 0.0f ? cam.cloud_params.x : cam.terrain_bounds.z;
        if (cam.cloud_side > 0 && cov > 0.0f && sun.y > 0.05f) {
            constexpr sampler cs(address::repeat, filter::linear);
            float inv_per = cam.cloud_params.z > 0.0f ? cam.cloud_params.z : (1.0f / 65536.0f);
            float2 cuv = (sp.xz + sun.xz * ((1300.0f - sp.y) / sun.y) + cam.cloud_pattern.xy) * inv_per;
            vis *= 1.0f - 0.75f * float(cmap.sample(cs, cuv, level(0.0f)).r);
        }
        if (use_mesh) {
            float4 mc = (ins.flags & 1u) != 0u ? ins.override_color
                      : float4(colors[gtri].rgb * sample_model_uv(tri_uvs, model_atlas, gtri, res.triangle_barycentric_coord), colors[gtri].w);
            bool pk = mc.w > 1.5f;
            float mir0 = pk ? float((uint(mc.w) >> 8u) & 255u) * (1.0f / 255.0f) : (0.04f + 0.50f * saturate(mc.w));
            float rgh = pk ? float(uint(mc.w) & 255u) * (1.0f / 255.0f) : (1.0f - 0.85f * saturate(mc.w));
            float3 to_eye = -rd;
            float mirrors = mir0 + (1.0f - mir0) * pow(1.0f - saturate(dot(n, to_eye)), 5.0f) * (1.0f - rgh);
            float3 rf = reflect(rd, n);
            float3 rsky = mix(float3(0.10f, 0.13f, 0.05f), sky_color(float3(rf.x, abs(rf.y), rf.z), sun),
                              smoothstep(-rgh - 0.02f, rgh + 0.02f, rf.y));
            float glint = pow(saturate(dot(n, normalize(sun + to_eye))), mix(400.0f, 8.0f, rgh)) * mix(2.0f, 0.1f, rgh) * vis;
            float3 base = mc.rgb * (daylight(n, sun, vis) + float3(0.10f, 0.11f, 0.05f) * (0.5f - 0.5f * n.y)) * (1.0f - mirrors);
            col = through_air(base + (rsky * mirrors + glint) * mix(float3(1.0f), mc.rgb, saturate(mir0)), t_hit, rd, sun);
        } else if (use_terr) {
            float bm = saturate(0.55f * rep_noise2(sp.xz * 0.085f, 1024.0f) + 0.45f * rep_noise2(sp.xz * 0.55f, 1024.0f));
            float3 gr = mix(float3(0.13f, 0.22f, 0.06f), float3(0.25f, 0.32f, 0.11f), bm);
            float3 alb = mix(mix(gr, float3(0.25f, 0.23f, 0.21f), saturate((0.90f - tn.y) * 4.0f)),
                             float3(0.60f, 0.50f, 0.33f), saturate(1.0f - (sp.y - cam.up.w) * 0.35f));
            col = through_air(alb * daylight(tn, sun, vis), t_hit, rd, sun);
        } else if (cam.terrain_side > 0) {
            float3 refl = eval_cloudy_sky(cam, cmap, sp, float3(rd.x, -rd.y, rd.z), sun);
            float fres = 0.06f + 0.88f * pow(1.0f - saturate(-rd.y), 4.0f);
            col = through_air(mix(float3(0.03f, 0.16f, 0.24f) * vis, refl, fres), t_hit, rd, sun);
        } else {
            float rad = length(sp.xz);
            float3 pad = (rad > 8.8f && rad < 9.4f) ? float3(0.85f, 0.68f, 0.10f)
                       : (rad < 11.5f ? float3(0.25f, 0.27f, 0.29f) : float3(0.14f, 0.28f, 0.10f));
            col = through_air(pad * daylight(float3(0, 1, 0), sun, vis), t_hit, rd, sun);
        }
    } else {
        col = eval_cloudy_sky(cam, cmap, ro, rd, sun);
    }
    uint3 q = uint3(sqrt(saturate(col)) * 255.0f);
    pixels[gid.y * uint(cam.width) + gid.x] = q.r | (q.g << 8u) | (q.b << 16u) | 0xFF000000u;
}
)METAL";

void write_ppm_rgba(const std::string& path, const std::uint32_t* rgba, int w, int h) {
    std::ofstream out(path, std::ios::binary);
    if (!out) { return; }
    out << "P6\n" << w << " " << h << "\n255\n";
    std::vector<std::uint8_t> rgb(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 3U);
    for (int i = 0; i < w * h; ++i) {
        const std::uint32_t p = rgba[i];
        rgb[static_cast<std::size_t>(i) * 3U + 0U] = static_cast<std::uint8_t>(p & 0xFFU);
        rgb[static_cast<std::size_t>(i) * 3U + 1U] = static_cast<std::uint8_t>((p >> 8U) & 0xFFU);
        rgb[static_cast<std::size_t>(i) * 3U + 2U] = static_cast<std::uint8_t>((p >> 16U) & 0xFFU);
    }
    out.write(reinterpret_cast<const char*>(rgb.data()), static_cast<std::streamsize>(rgb.size()));
}

}  // namespace

NativeMetalRtResult benchmark_native_metal_rt(
    std::span<const physics::MeshTriangle> tris,
    std::span<const physics::RtBlasSlice> blas_slices,
    std::span<const physics::RtInstanceDesc> rt_instances,
    std::span<const LoomInstance> instances,
    std::span<const TriColor> colors,
    std::span<const float> terrain,
    const RenderCamera& cam,
    int iters,
    std::span<const TriUv> tri_uvs,
    std::span<const std::uint32_t> model_atlas) {
    NativeMetalRtResult out{};
    @autoreleasepool {
        id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
        if (!dev || ![dev supportsRaytracing]) { return out; }
        id<MTLCommandQueue> q = [dev newCommandQueue];
        MTLResidencySetDescriptor* rdesc = [MTLResidencySetDescriptor new];
        id<MTLResidencySet> res = [dev newResidencySetWithDescriptor:rdesc error:nil];
        [q addResidencySet:res];

        NSError* err = nil;
        MTLCompileOptions* opts = [MTLCompileOptions new];
        opts.mathMode = MTLMathModeFast;
        id<MTLLibrary> lib = [dev newLibraryWithSource:@(kNativeMetalRtSource) options:opts error:&err];
        if (!lib) {
            std::printf("[Native Metal RT] compile error: %s\n", err.localizedDescription.UTF8String);
            return out;
        }
        id<MTLFunction> fn = [lib newFunctionWithName:@"native_metal_rt_shade"];
        id<MTLFunction> fn_cl = [lib newFunctionWithName:@"native_metal_rt_bake_clouds"];
        id<MTLComputePipelineState> pso = [dev newComputePipelineStateWithFunction:fn error:&err];
        id<MTLComputePipelineState> pso_cl = [dev newComputePipelineStateWithFunction:fn_cl error:&err];
        if (!pso || !pso_cl) { return out; }

        physics::MetalRtAccel accel((__bridge void*)dev, (__bridge void*)q, (__bridge void*)res);
        bool dirty = false;
        if (!accel.sync_blas(tris, blas_slices, dirty)) { return out; }
        const auto tlas_mem = accel.sync_tlas(rt_instances, dirty);
        if (!tlas_mem.data) { return out; }
        if (dirty) { [res commit]; [res requestResidency]; }

        // Stamp camera fields identically to `LoomWorldRenderer::submit_eye`.
        RenderCamera sc = cam;
        sc.tlas_count = static_cast<std::int32_t>(instances.size());
        sc.inst_count = static_cast<std::int32_t>(instances.size());
        sc.fwd[3] = 1.0F / static_cast<float>(std::max(1, cam.width));
        sc.terrain_bounds[3] = 1.0F / static_cast<float>(std::max(1, cam.height));
        if (!terrain.empty()) {
            const auto [lo, hi] = std::ranges::minmax_element(terrain);
            sc.terrain_bounds[0] = *lo;
            sc.terrain_bounds[1] = *hi;
        }
        if (sc.cloud_params[0] <= 0.0F && cam.terrain_bounds[2] > 0.0F) { sc.cloud_params[0] = cam.terrain_bounds[2]; }
        if (sc.cloud_params[2] <= 0.0F) { sc.cloud_params[2] = 1.0F / kCloudPeriodMetres; }
        sc.cloud_side = kCloudMapSize;

        // Bake 1024x1024 2-layer periodic cloud map once (cached across frames, matching LoomBakeClouds).
        const auto cs = static_cast<NSUInteger>(kCloudMapSize);
        MTLTextureDescriptor* cdesc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                         width:cs height:cs mipmapped:NO];
        cdesc.storageMode = MTLStorageModePrivate;
        cdesc.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
        id<MTLTexture> cmap = [dev newTextureWithDescriptor:cdesc];
        {
            const CloudBakeParams cp{kCloudMapSize, sc.cloud_seed, sc.cloud_params[0], sc.cloud_params[1],
                                     {sc.sun[0], sc.sun[1], sc.sun[2], 0.0F}, {}};
            id<MTLCommandBuffer> cb = [q commandBuffer];
            id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
            [enc setComputePipelineState:pso_cl];
            [enc setBytes:&cp length:sizeof(cp) atIndex:0];
            [enc setTexture:cmap atIndex:0];
            [enc dispatchThreads:MTLSizeMake(cs, cs, 1) threadsPerThreadgroup:MTLSizeMake(8, 8, 1)];
            [enc endEncoding];
            [cb commit];
            [cb waitUntilCompleted];
        }

        const std::vector<TriUv> fallback_uvs(std::max<std::size_t>(1U, tris.size()), TriUv{});
        const std::array<std::uint32_t, 16> fallback_atlas{};
        const auto uv_span = tri_uvs.size() >= tris.size() ? tri_uvs : std::span<const TriUv>{fallback_uvs};
        const auto atlas_span = !model_atlas.empty() ? model_atlas : std::span<const std::uint32_t>{fallback_atlas};

        id<MTLBuffer> b_cam = [dev newBufferWithBytes:&sc length:sizeof(RenderCamera) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_inst = [dev newBufferWithBytes:instances.data() length:std::max<std::size_t>(64, instances.size_bytes()) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_tris = [dev newBufferWithBytes:tris.data() length:std::max<std::size_t>(64, tris.size_bytes()) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_col = [dev newBufferWithBytes:colors.data() length:std::max<std::size_t>(64, colors.size_bytes()) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_terr = [dev newBufferWithBytes:terrain.data() length:std::max<std::size_t>(64, terrain.size_bytes()) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_uv = [dev newBufferWithBytes:uv_span.data() length:std::max<std::size_t>(64, uv_span.size_bytes()) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_atlas = [dev newBufferWithBytes:atlas_span.data() length:std::max<std::size_t>(64, atlas_span.size_bytes()) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_pix = [dev newBufferWithLength:static_cast<std::size_t>(cam.width) * static_cast<std::size_t>(cam.height) * 4U options:MTLResourceStorageModeShared];

        auto run_mode = [&](std::uint32_t do_sh) -> double {
            double sum = 0.0;
            const MTLSize grid = MTLSizeMake(static_cast<NSUInteger>(cam.width), static_cast<NSUInteger>(cam.height), 1);
            const MTLSize tg = MTLSizeMake(8, 8, 1);
            for (int i = -2; i < iters; ++i) {
                id<MTLCommandBuffer> cb = [q commandBuffer];
                id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
                [enc setComputePipelineState:pso];
                [enc setBuffer:b_cam offset:0 atIndex:0];
                [enc setAccelerationStructure:(__bridge id<MTLAccelerationStructure>)accel.tlas_object() atBufferIndex:1];
                [enc setBuffer:b_inst offset:0 atIndex:2];
                [enc setBuffer:b_tris offset:0 atIndex:3];
                [enc setBuffer:b_col offset:0 atIndex:4];
                [enc setBuffer:b_terr offset:0 atIndex:5];
                [enc setBuffer:b_pix offset:0 atIndex:6];
                [enc setBytes:&do_sh length:sizeof(do_sh) atIndex:7];
                [enc setBuffer:b_uv offset:0 atIndex:8];
                [enc setBuffer:b_atlas offset:0 atIndex:9];
                [enc setTexture:cmap atIndex:0];
                accel.encode_resources((__bridge void*)enc);
                [enc dispatchThreads:grid threadsPerThreadgroup:tg];
                [enc endEncoding];
                [cb commit];
                [cb waitUntilCompleted];
                if (i >= 0) { sum += ([cb GPUEndTime] - [cb GPUStartTime]) * 1000.0; }
            }
            return sum / static_cast<double>(iters);
        };
        out.primary_shade_ms = run_mode(0U);
        out.primary_plus_rt_shadow_ms = run_mode(1U);
        if (const char* dump_prefix = std::getenv("VW_METAL_RT_DUMP"); dump_prefix != nullptr && dump_prefix[0] != '\0') {
            static int dump_idx = 0;
            const std::string path = std::string(dump_prefix) + "_" + std::to_string(dump_idx++) + ".ppm";
            write_ppm_rgba(path, static_cast<const std::uint32_t*>(b_pix.contents), cam.width, cam.height);
            std::printf("  [Native Metal RT] Saved %s\n", path.c_str());
        }
        out.ok = true;
    }
    return out;
}

}  // namespace vw::loom_render
