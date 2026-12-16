#include "MetalNativeRtBench.hpp"

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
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
};

struct Tri { float4 a, e1, e2, normal; };
struct Inst { float4 r0, r1, r2, n0, n1, n2, color; int blas_off, tri_base, flags, pad; };

inline float sample_h(device const float* t, int side, float gx, float gz) {
    float cx = clamp(gx, 0.0f, float(side - 2));
    float cz = clamp(gz, 0.0f, float(side - 2));
    int x0 = int(cx), z0 = int(cz);
    float fx = cx - float(x0), fz = cz - float(z0);
    int idx = z0 * side + x0;
    float h00 = t[idx], h10 = t[idx + 1], h01 = t[idx + side], h11 = t[idx + side + 1];
    return mix(mix(h00, h10, fx), mix(h01, h11, fx), fz);
}

inline bool trace_terr(device const float* t, int side, float4 torig, float4 tbounds,
                       float3 ro, float3 rd, float max_t, thread float& out_t, thread float3& out_n) {
    if (side <= 1 || max_t <= 0.01f) return false;
    float top_y = tbounds.y + 0.15f;
    if (ro.y > top_y && (ro.y + rd.y * max_t) > top_y) return false;
    float step = max_t * (1.0f / 36.0f);
    float prev_t = 0.0f;
    for (int i = 1; i <= 36; ++i) {
        float ct = float(i) * step;
        float3 p = ro + rd * ct;
        float gx = (p.x - torig.x) * torig.w, gz = (p.z - torig.y) * torig.w;
        if (gx >= 0.0f && gz >= 0.0f && gx <= float(side - 1) && gz <= float(side - 1)) {
            float h = sample_h(t, side, gx, gz);
            if (p.y <= h) {
                float lo = prev_t, hi = ct;
                for (int b = 0; b < 4; ++b) {
                    float m = 0.5f * (lo + hi);
                    float3 mp = ro + rd * m;
                    float mh = sample_h(t, side, (mp.x - torig.x) * torig.w, (mp.z - torig.y) * torig.w);
                    if (mp.y <= mh) hi = m; else lo = m;
                }
                out_t = hi;
                float3 hp = ro + rd * hi;
                float hgx = (hp.x - torig.x) * torig.w, hgz = (hp.z - torig.y) * torig.w;
                float hx = sample_h(t, side, hgx + 0.5f, hgz) - sample_h(t, side, hgx - 0.5f, hgz);
                float hz = sample_h(t, side, hgx, hgz + 0.5f) - sample_h(t, side, hgx, hgz - 0.5f);
                out_n = normalize(float3(-hx, torig.z, -hz));
                return true;
            }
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
    device uchar4* pixels [[buffer(6)]],
    constant uint& do_rt_shadow [[buffer(7)]],
    uint2 gid [[thread_position_in_grid]]) {
    if (int(gid.x) >= cam.width || int(gid.y) >= cam.height) return;
    float u = (float(gid.x) + 0.5f) / float(cam.width);
    float v = (float(gid.y) + 0.5f) / float(cam.height);
    float ndcx = u * 2.0f - 1.0f;
    float ndcy = 1.0f - v * 2.0f;
    float3 ro = cam.pos.xyz;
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
    float3 sun = cam.sun.xyz;
    if (use_mesh || use_terr || use_sea) {
        float t_hit = use_mesh ? r_dist : (use_sea ? t_sea : tt);
        float3 n = tn;
        float3 alb = float3(0.32f, 0.48f, 0.22f);
        if (use_mesh) {
            uint iid = res.instance_id;
            Inst ins = insts[iid];
            int gtri = ins.tri_base + int(res.primitive_id);
            float3 ln = tris[gtri].normal.xyz;
            n = normalize(float3(dot(ins.n0.xyz, ln), dot(ins.n1.xyz, ln), dot(ins.n2.xyz, ln)));
            if (dot(n, rd) > 0.0f) n = -n;
            alb = (ins.flags & 1) ? ins.color.rgb : colors[gtri].rgb;
        } else if (use_sea) {
            n = float3(0, 1, 0);
            alb = float3(0.08f, 0.28f, 0.46f);
        }
        float vis = 1.0f;
        float ndl = max(0.0f, dot(n, sun));
        if (do_rt_shadow != 0u && ndl > 0.01f && t_hit < 110.0f) {
            float3 sp = ro + rd * t_hit + n * 0.02f;
            intersector<triangle_data, instancing> sitor;
            sitor.assume_geometry_type(geometry_type::triangle);
            sitor.force_opacity(forced_opacity::opaque);
            sitor.accept_any_intersection(true);
            auto sres = sitor.intersect(ray(sp, sun, 0.01f, 120.0f), tlas, 2u);
            if (sres.type != intersection_type::none) vis = 0.0f;
        }
        float3 lit = alb * (0.28f + 0.85f * ndl * vis);
        float fog = clamp(t_hit / fog_d, 0.0f, 1.0f);
        col = mix(lit, cam.sky_horizon.rgb, fog * fog);
    } else {
        float t = clamp(rd.y * 1.5f, 0.0f, 1.0f);
        col = mix(cam.sky_horizon.rgb, cam.sky_zenith.rgb, t);
    }
    col = clamp(col / (col + 0.5f) * 1.5f, 0.0f, 1.0f);
    pixels[gid.y * uint(cam.width) + gid.x] =
        uchar4(uchar(col.r * 255.0f), uchar(col.g * 255.0f), uchar(col.b * 255.0f), 255);
}
)METAL";

}  // namespace

NativeMetalRtResult benchmark_native_metal_rt(
    std::span<const physics::MeshTriangle> tris,
    std::span<const physics::RtBlasSlice> blas_slices,
    std::span<const physics::RtInstanceDesc> rt_instances,
    std::span<const LoomInstance> instances,
    std::span<const TriColor> colors,
    std::span<const float> terrain,
    const RenderCamera& cam,
    int iters) {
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
        id<MTLComputePipelineState> pso = [dev newComputePipelineStateWithFunction:fn error:&err];
        if (!pso) { return out; }

        physics::MetalRtAccel accel((__bridge void*)dev, (__bridge void*)q, (__bridge void*)res);
        bool dirty = false;
        if (!accel.sync_blas(tris, blas_slices, dirty)) { return out; }
        const auto tlas_mem = accel.sync_tlas(rt_instances, dirty);
        if (!tlas_mem.data) { return out; }
        if (dirty) { [res commit]; [res requestResidency]; }

        id<MTLBuffer> b_cam = [dev newBufferWithBytes:&cam length:sizeof(RenderCamera) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_inst = [dev newBufferWithBytes:instances.data() length:std::max<std::size_t>(64, instances.size_bytes()) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_tris = [dev newBufferWithBytes:tris.data() length:std::max<std::size_t>(64, tris.size_bytes()) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_col = [dev newBufferWithBytes:colors.data() length:std::max<std::size_t>(64, colors.size_bytes()) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_terr = [dev newBufferWithBytes:terrain.data() length:std::max<std::size_t>(64, terrain.size_bytes()) options:MTLResourceStorageModeShared];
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
        out.ok = true;
    }
    return out;
}

}  // namespace vw::loom_render
