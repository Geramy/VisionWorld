#include <metal_stdlib>
#include <metal_raytracing>
#include "Atmosphere.h"
#include "CloudNoise.h"
#include "GroundMix.h"
#include "GroundTexture.h"

using namespace metal;
using namespace metal::raytracing;

struct MetalRtCam {
    int width, height, tlas_count, terrain_side;
    float4 pos, right, up, fwd, sun, terrain_origin, sky_horizon, sky_zenith, terrain_bounds;
    int shadow_tlas_offset, shadow_tlas_count, inst_count, render_flags, pixel_offset, tiles_x, tiles_y, quant_ready;
    float4 q_origin, q_scale, q_sh_origin, q_sh_scale, sh_right, sh_up, sh_fwd;
    int shadow_side; uint cloud_seed; int cloud_side, ground_tex_size;
    float4 cloud_pattern, cloud_params, ground_params;
};
struct MetalRtCloudBake { int side; uint seed; float cover, change; float4 sun_dir, pad; };
struct MetalRtTri { float4 a, e1, e2, normal; };
struct MetalRtInst {
    float4 inv0, inv1, inv2, rot0, rot1, rot2;
    int blas_off, blas_cnt, tri_base; uint flags;
    float4 override_color;
};
struct MetalRtTriUv { float u0, v0, du1, dv1, du2, dv2; int tex_off, tex_side; uint n0, n1, n2, smooth_flags; };
static float3 unpack_oct_n(uint pk) {
    const float2 o = float2(float(pk & 65535u), float(pk >> 16u)) * (2.0f / 65535.0f) - 1.0f;
    const float nz = 1.0f - abs(o.x) - abs(o.y), t = max(-nz, 0.0f);
    return normalize(float3(o.x + (o.x >= 0.0f ? -t : t), o.y + (o.y >= 0.0f ? -t : t), nz));
}

static float cloud_layer(float2 w, float chg, uint seed, uint layer, uint2 cells, float clear, int detail) {
    float sum = 0.0f, str = 0.5f;
    for (int i = 0; i < detail; ++i) {
        const uint2 per = cells << uint(i); const uint pace = uint(i + 1);
        sum += str * repeating_noise(float3(w * float2(per), chg * float(pace)),
                                     uint3(per, uint(VWCloudChangePeriod) * pace), seed + layer * 31u + uint(i));
        str *= 0.5f;
    }
    return smoothstep(clear, clear + 0.17f, sum + str * 0.97f);
}

kernel void metal_rt_bake_clouds(constant MetalRtCloudBake& cp [[buffer(0)]],
                                 texture2d<half, access::write> cmap [[texture(0)]],
                                 uint2 gid [[thread_position_in_grid]]) {
    if (int(gid.x) >= cp.side || int(gid.y) >= cp.side) { return; }
    if (cp.cover <= 0.0f) { cmap.write(half4(0.0h, 0.0h, 0.0h, 1.0h), gid); return; }
    const float2 w = (float2(gid) + 0.5f) / float(cp.side) + 2.0f, s_xz = cp.sun_dir.xz;
    const float2 sw = w + s_xz * (rsqrt(max(dot(s_xz, s_xz), 1e-6f)) * (170.0f / 65536.0f));
    const float chg = cp.change + 64.0f, cl0 = mix(0.78f, 0.22f, cp.cover), cl1 = mix(0.78f, 0.22f, cp.cover * 0.8f);
    cmap.write(half4(half(cloud_layer(w, chg, cp.seed, 0u, uint2(64u), cl0, 6)),
                     half(cloud_layer(sw, chg, cp.seed, 0u, uint2(64u), cl0, 4)),
                     half(cloud_layer(w, chg, cp.seed, 1u, uint2(14u, 30u), cl1, 5)), 1.0h), gid);
}

static float sample_h(device const float* t, int side, float gx, float gz) {
    const float cx = clamp(gx, 0.0f, float(side - 2)), cz = clamp(gz, 0.0f, float(side - 2));
    const int x0 = int(cx), z0 = int(cz), idx = z0 * side + x0;
    return mix(mix(t[idx], t[idx + 1], cx - float(x0)), mix(t[idx + side], t[idx + side + 1], cx - float(x0)), cz - float(z0));
}

static bool trace_terrain(device const float* t, int side, float4 to, float4 tb,
                          float3 ro, float3 rd, float max_t, thread float& out_t, thread float3& out_n) {
    if (side <= 1 || max_t <= 0.01f || (ro.y > tb.y + 0.15f && (ro.y + rd.y * max_t) > tb.y + 0.15f)) { return false; }
    const float step = max_t * (1.0f / 40.0f); float prev_t = 0.0f;
    for (int i = 1; i <= 40; ++i) {
        const float ct = float(i) * step; const float3 p = ro + rd * ct;
        const float gx = (p.x - to.x) * to.w, gz = (p.z - to.y) * to.w;
        if (gx >= 0.0f && gz >= 0.0f && gx <= float(side - 1) && gz <= float(side - 1) && p.y <= sample_h(t, side, gx, gz)) {
            float lo = prev_t, hi = ct;
            for (int b = 0; b < 4; ++b) {
                const float m = 0.5f * (lo + hi); const float3 mp = ro + rd * m;
                if (mp.y <= sample_h(t, side, (mp.x - to.x) * to.w, (mp.z - to.y) * to.w)) { hi = m; } else { lo = m; }
            }
            out_t = hi; const float3 hp = ro + rd * hi;
            const float hgx = (hp.x - to.x) * to.w, hgz = (hp.z - to.y) * to.w;
            out_n = normalize(float3(sample_h(t, side, hgx - 0.5f, hgz) - sample_h(t, side, hgx + 0.5f, hgz),
                                     to.z, sample_h(t, side, hgx, hgz - 0.5f) - sample_h(t, side, hgx, hgz + 0.5f)));
            return true;
        }
        prev_t = ct;
    }
    return false;
}

static float3 eval_cloudy_sky(constant MetalRtCam& cam, texture2d<half, access::sample> cmap,
                              float3 ro, float3 rd, float3 sun) {
    float3 col = sky_color(rd, sun);
    const float cov = cam.cloud_params.x > 0.0f ? cam.cloud_params.x : cam.terrain_bounds.z;
    if (rd.y <= 0.03f || cov <= 0.0f || cam.cloud_side <= 0) { return col; }
    constexpr sampler cs(address::repeat, filter::linear);
    const float inv_p = cam.cloud_params.z > 0.0f ? cam.cloud_params.z : (1.0f / 65536.0f), f = saturate(dot(rd, sun));
    const float hs = smoothstep(0.06f, 0.30f, rd.y) * 0.45f;
    if (hs > 0.0f) {
        const float2 huv = (ro.xz + rd.xz * ((5200.0f - ro.y) / rd.y) + cam.cloud_pattern.zw) * inv_p;
        col = mix(col, float3(0.93f, 0.95f, 0.98f) + float3(1.0f, 0.85f, 0.6f) * pow(f, 24.0f) * 0.4f,
                  float(cmap.sample(cs, huv, level(0.0f)).b) * hs);
    }
    const float2 luv = (ro.xz + rd.xz * ((1300.0f - ro.y) / rd.y) + cam.cloud_pattern.xy) * inv_p;
    const half2 lo = cmap.sample(cs, luv, level(0.0f)).rg;
    if (lo.x > 0.0h) {
        const float thick = float(lo.x), light = exp(-0.8f * float(lo.y) - 0.35f * thick);
        const float3 cl = mix(float3(0.50f, 0.57f, 0.67f), float3(1.0f, 0.97f, 0.92f), light) + float3(1.0f, 0.85f, 0.6f) * pow(f, 16.0f) * 0.35f * light;
        col = mix(col, cl, smoothstep(0.03f, 0.16f, rd.y) * thick * 0.94f);
    }
    return col;
}

static float3 sample_model_uv(device const MetalRtTriUv* uvs, device const uint* atlas, int gtri, float2 b) {
    const MetalRtTriUv tu = uvs[gtri]; if (tu.tex_side <= 0) { return float3(1.0f); }
    const float2 tc = fract(float2(tu.u0 + b.x * tu.du1 + b.y * tu.du2, tu.v0 + b.x * tu.dv1 + b.y * tu.dv2)) * float(tu.tex_side) - 0.5f + float(tu.tex_side), f = tc - floor(tc);
    const int x0 = int(tc.x) % tu.tex_side, y0 = int(tc.y) % tu.tex_side, x1 = (x0 + 1) % tu.tex_side, y1 = (y0 + 1) % tu.tex_side;
    const auto up = [&](int i) { const uint p = atlas[tu.tex_off + i]; return float3(p & 255u, (p >> 8u) & 255u, (p >> 16u) & 255u) * (1.0f / 255.0f); };
    const float3 s = mix(mix(up(y0 * tu.tex_side + x0), up(y0 * tu.tex_side + x1), f.x), mix(up(y1 * tu.tex_side + x0), up(y1 * tu.tex_side + x1), f.x), f.y);
    return s * s;
}

static void eval_ground_atlas(constant MetalRtCam& cam, texture2d_array<half, access::sample> gdet,
                              sampler gsamp, float3 p, float3 tn, float3 rd, float dist,
                              thread float3& out_alb, thread float3& out_n) {
    const float2 place = p.xz + cam.ground_params.xy; const float h_sea = p.y - cam.up.w;
    const float4 sh = ground_shares(WorkedOutGroundNoise{}, place, h_sea, tn.y);
    const float sv[4] = {saturate((1.0f - sh.x - sh.y - sh.z) * 1.04f - 0.02f), saturate(sh.x * 1.04f - 0.02f),
                         saturate(sh.z * 1.04f - 0.02f), saturate(sh.y * 1.04f - 0.02f)};
    int k0 = sv[1] > sv[0] ? 1 : 0, k1 = 1 - k0;
    for (int i = 2; i < 4; ++i) { if (sv[i] > sv[k0]) { k1 = k0; k0 = i; } else if (sv[i] > sv[k1]) { k1 = i; } }
    const GroundLevels lv = ground_levels(dist);
    const float pix_m = dist * 2.0f * cam.pos.w * cam.terrain_bounds.w;
    const float foot_m = max(pix_m, pix_m / (4.0f * max(abs(dot(rd, tn)), 0.12f))) * 1.5f;
    const VWGround kinds[4] = {VWGroundGrass, VWGroundSoil, lies_in_snow(h_sea) ? VWGroundSnow : VWGroundSand, VWGroundRock};
    float3 acc_c = 0.0f, acc_l = 0.0f; float acc_w = 0.0f; const int ks[2] = {k0, k1};
    for (int bi = 0; bi < 2; ++bi) {
        const float share = sv[ks[bi]]; if (share <= 0.0f) { continue; }
        const VWGround kind = kinds[ks[bi]]; half3 dc = 1.0h; half2 ds = 0.0h;
        for (int li = 0; li < 2; ++li) {
            if (lv.shares[li] <= 0.0h || (bi == 1 && li == 1)) { continue; }
            const int l = lv.levels[li]; const float per_m = exp2(-3.0f * float(l)); const float2 tiles = place * per_m;
            const float num = repeating_noise(tiles, max(1.0f, 1024.0f * per_m)) * 20.0f;
            const float ne = 2.0f * round(num * 0.5f), no = 2.0f * floor(num * 0.5f) + 1.0f;
            const half sec = half(smoothstep(0.42f, 0.58f, abs(num - ne)));
            const float mip = log2(max(foot_m * per_m * float(cam.ground_tex_size), 1.0f));
            const VWGround tex = ((l > 0 && kind != VWGroundRock) || (l < 0 && kind == VWGroundGrass)) ? VWGroundWide : kind;
            half4 raw = gdet.sample(gsamp, tiles + patch_shift(ne), tex, level(mip));
            if (bi == 0 && li == 0 && sec > 0.0h) { raw = mix(raw, gdet.sample(gsamp, tiles + patch_shift(no), tex, level(mip)), sec); }
            const GroundDetail gd = ground_detail(tex, raw);
            const half str = kind == VWGroundRock ? (l < 2 ? 1.0h : 0.5h)
                           : (l > 0 ? (ks[bi] == 2 ? 0.4h : (l == 1 ? 1.0h : 0.65h)) : (l < 0 ? 0.7h : 1.0h));
            const half w = lv.shares[li] * str;
            dc *= mix(half3(1.0h), gd.color, w); ds += w * gd.slope;
        }
        const float bri = dot(float3(dc), float3(0.33f)), wt = share * share * (0.02f + bri * bri);
        acc_c += wt * float3(dc) * ground_color(kind, sh.w); acc_l += wt * float3(float(ds.x), 0.0f, float(ds.y)); acc_w += wt;
    }
    const float inv_w = 1.0f / max(acc_w, 0.001f);
    out_alb = acc_c * inv_w; out_n = normalize(tn + acc_l * inv_w);
}

kernel void metal_rt_world(
    constant MetalRtCam& cam [[buffer(0)]], instance_acceleration_structure tlas [[buffer(1)]],
    device const MetalRtInst* insts [[buffer(2)]], device const MetalRtTri* tris [[buffer(3)]],
    device const float4* colors [[buffer(4)]], device const float* terrain [[buffer(5)]],
    device uint* pixels [[buffer(6)]], device const MetalRtTriUv* tri_uvs [[buffer(7)]],
    device const uint* model_atlas [[buffer(8)]],
    texture2d_array<half, access::sample> gdetail [[texture(VWTextureIndexGroundDetail)]],
    texture2d<half, access::sample> cmap [[texture(1)]], sampler gsamp [[sampler(VWSamplerIndexGround)]],
    uint2 gid [[thread_position_in_grid]]) {
    if (int(gid.x) >= cam.width || int(gid.y) >= cam.height) { return; }
    const float ndcx = (float(gid.x) + 0.5f) * cam.fwd.w * 2.0f - 1.0f, ndcy = 1.0f - (float(gid.y) + 0.5f) * cam.terrain_bounds.w * 2.0f;
    const float3 ro = cam.pos.xyz, sun = cam.sun.xyz;
    const float3 rd = normalize(cam.fwd.xyz + cam.right.xyz * (ndcx * cam.right.w * cam.pos.w) + cam.up.xyz * (ndcy * cam.pos.w));
    const float fog_d = cam.sky_horizon.w, t_sea = rd.y < -1e-5f ? (cam.up.w - ro.y) / rd.y : fog_d;
    const bool sea_ok = (rd.y < -1e-5f) && (t_sea > 0.01f) && (t_sea < fog_d);
    const float rt_cap = sea_ok ? (t_sea + 0.015f) : fog_d;

    bool r_did = false; float r_dist = rt_cap; uint r_inst = 0u, r_prim = 0u; float2 r_bary = 0.0f;
    if (cam.tlas_count > 0 && cam.inst_count > 0) {
        intersector<triangle_data, instancing> itor;
        itor.assume_geometry_type(geometry_type::triangle); itor.force_opacity(forced_opacity::opaque); itor.accept_any_intersection(false);
        const auto res = itor.intersect(ray(ro, rd, 0.001f, rt_cap), tlas, 1u);
        if ((r_did = (res.type != intersection_type::none))) { r_dist = res.distance; r_inst = res.instance_id; r_prim = res.primitive_id; r_bary = res.triangle_barycentric_coord; }
    }
    float tt = r_did ? (r_dist + 0.5f) : (sea_ok ? t_sea : fog_d); float3 tn = float3(0.0f, 1.0f, 0.0f);
    const bool th = trace_terrain(terrain, cam.terrain_side, cam.terrain_origin, cam.terrain_bounds, ro, rd, tt, tt, tn);
    const bool use_mesh = r_did && !(th && (tt + 0.015f < r_dist));
    const bool use_sea = !use_mesh && sea_ok && (!th || t_sea < tt), use_terr = !use_mesh && !use_sea && th;

    float3 col;
    if (use_mesh || use_terr || use_sea) {
        const float t_hit = use_mesh ? r_dist : (use_sea ? t_sea : tt); const float3 sp = ro + rd * t_hit;
        float3 n = use_sea ? float3(0.0f, 1.0f, 0.0f) : tn; int gtri = 0; MetalRtInst ins{};
        if (use_mesh) {
            ins = insts[r_inst]; gtri = ins.tri_base + int(r_prim); float3 ln = tris[gtri].normal.xyz;
            if ((ins.flags & 30u) != 0u) {
                const float3 lp = float3(dot(ins.inv0.xyz, sp) + ins.inv0.w, dot(ins.inv1.xyz, sp) + ins.inv1.w, dot(ins.inv2.xyz, sp) + ins.inv2.w);
                if ((ins.flags & 2u) != 0u) { ln = lp; }
                else if ((ins.flags & 4u) != 0u) { ln = abs(lp.y) > 0.495f ? float3(0.0f, lp.y > 0.0f ? 1.0f : -1.0f, 0.0f) : float3(lp.x, 0.0f, lp.z); }
                else if ((ins.flags & 8u) != 0u) { ln = lp.y < -0.495f ? float3(0.0f, -1.0f, 0.0f) : float3(lp.x, 0.5f * length(lp.xz), lp.z); }
                else { ln = max(abs(lp) - 0.46f, 0.0f) * select(float3(-1.0f), float3(1.0f), lp >= 0.0f); }
            } else if (tri_uvs[gtri].smooth_flags != 0u) {
                const MetalRtTriUv tu = tri_uvs[gtri];
                ln = normalize(unpack_oct_n(tu.n0) * saturate(1.0f - r_bary.x - r_bary.y) + unpack_oct_n(tu.n1) * r_bary.x + unpack_oct_n(tu.n2) * r_bary.y);
            }
            n = normalize(float3(dot(ins.rot0.xyz, ln), dot(ins.rot1.xyz, ln), dot(ins.rot2.xyz, ln)));
            if (dot(n, rd) > 0.0f) { n = -n; }
        }
        float vis = 1.0f;
        if (cam.tlas_count > 0 && dot(n, sun) > 0.01f && t_hit < (use_mesh ? 110.0f : 95.0f)) {
            intersector<triangle_data, instancing> sitor;
            sitor.assume_geometry_type(geometry_type::triangle); sitor.force_opacity(forced_opacity::opaque); sitor.accept_any_intersection(true);
            if (sitor.intersect(ray(sp + n * 0.02f, sun, 0.01f, 120.0f), tlas, 2u).type != intersection_type::none) { vis = 0.0f; }
        }
        const float cov = cam.cloud_params.x > 0.0f ? cam.cloud_params.x : cam.terrain_bounds.z;
        if (cam.cloud_side > 0 && cov > 0.0f && sun.y > 0.05f) {
            constexpr sampler cs(address::repeat, filter::linear);
            const float inv_p = cam.cloud_params.z > 0.0f ? cam.cloud_params.z : (1.0f / 65536.0f);
            vis *= 1.0f - 0.75f * float(cmap.sample(cs, (sp.xz + sun.xz * ((1300.0f - sp.y) / sun.y) + cam.cloud_pattern.xy) * inv_p, level(0.0f)).r);
        }
        if (use_mesh) {
            const float4 mc = (ins.flags & 1u) != 0u ? ins.override_color : float4(colors[gtri].rgb * sample_model_uv(tri_uvs, model_atlas, gtri, r_bary), colors[gtri].w);
            const bool pk = mc.w > 1.5f; const float mir0 = pk ? float((uint(mc.w) >> 8u) & 255u) * (1.0f / 255.0f) : (0.04f + 0.50f * saturate(mc.w)), rgh = pk ? float(uint(mc.w) & 255u) * (1.0f / 255.0f) : (1.0f - 0.85f * saturate(mc.w));
            const float3 to_eye = -rd, rf = reflect(rd, n);
            const float mirrors = mir0 + (1.0f - mir0) * pow(1.0f - saturate(dot(n, to_eye)), 5.0f) * (1.0f - rgh);
            const float3 rsky = mix(float3(0.10f, 0.13f, 0.05f), sky_color(float3(rf.x, abs(rf.y), rf.z), sun), smoothstep(-rgh - 0.02f, rgh + 0.02f, rf.y));
            const float glint = pow(saturate(dot(n, normalize(sun + to_eye))), mix(400.0f, 8.0f, rgh)) * mix(2.0f, 0.1f, rgh) * vis;
            const float3 base = mc.rgb * (daylight(n, sun, vis) + float3(0.10f, 0.11f, 0.05f) * (0.5f - 0.5f * n.y)) * (1.0f - mirrors);
            col = through_air(base + (rsky * mirrors + glint) * mix(float3(1.0f), mc.rgb, saturate(mir0)), rd * t_hit, sun);
        } else if (use_terr) {
            float3 alb, gn = tn;
            if (cam.ground_tex_size > 0) { eval_ground_atlas(cam, gdetail, gsamp, sp, tn, rd, t_hit, alb, gn); }
            else {
                const float bm = saturate(0.55f * repeating_noise(sp.xz * 0.085f, 1024.0f) + 0.45f * repeating_noise(sp.xz * 0.55f, 1024.0f));
                alb = mix(mix(mix(float3(0.13f, 0.22f, 0.06f), float3(0.25f, 0.32f, 0.11f), bm), float3(0.25f, 0.23f, 0.21f), saturate((0.90f - tn.y) * 4.0f)), float3(0.60f, 0.50f, 0.33f), saturate(1.0f - (sp.y - cam.up.w) * 0.35f));
            }
            col = through_air(alb * daylight(gn, sun, vis), rd * t_hit, sun);
        } else if (cam.terrain_side > 0) {
            const float3 refl = eval_cloudy_sky(cam, cmap, sp, float3(rd.x, -rd.y, rd.z), sun);
            col = through_air(mix(float3(0.03f, 0.16f, 0.24f) * vis, refl, 0.06f + 0.88f * pow(1.0f - saturate(-rd.y), 4.0f)), rd * t_hit, sun);
        } else {
            const float rad = length(sp.xz);
            const float3 pad = (rad > 8.8f && rad < 9.4f) ? float3(0.85f, 0.68f, 0.10f) : (rad < 11.5f ? float3(0.25f, 0.27f, 0.29f) : float3(0.14f, 0.28f, 0.10f));
            col = through_air(pad * daylight(float3(0.0f, 1.0f, 0.0f), sun, vis), rd * t_hit, sun);
        }
    } else { col = eval_cloudy_sky(cam, cmap, ro, rd, sun); }
    const uint3 q = uint3(sqrt(saturate(col)) * 255.0f);
    pixels[cam.pixel_offset + int(gid.y) * cam.width + int(gid.x)] = q.r | (q.g << 8u) | (q.b << 16u) | 0xFF000000u;
}
