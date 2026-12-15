#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <VWPhysics/Backends/Loom/ChipMeshContacts.hpp>
#include <VWPhysics/Backends/Loom/MetalChip.hpp>
#include <VWPhysics/Queries/ShapeRay.hpp>
#include <VWPhysics/Registry/Catalogue.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <vector>

using namespace vw::physics;

namespace {

void build_mesh(std::vector<Real3>& pts, std::vector<std::uint32_t>& idx, int grid) {
    auto add_wall = [&](Real3 o, Real3 u, Real3 v) {
        const auto base = static_cast<std::uint32_t>(pts.size());
        for (int j = 0; j <= grid; ++j) {
            const float tj = static_cast<float>(j) / static_cast<float>(grid);
            for (int i = 0; i <= grid; ++i) {
                const float ti = static_cast<float>(i) / static_cast<float>(grid);
                pts.push_back(o + u * ti + v * tj);
            }
        }
        const auto stride = static_cast<std::uint32_t>(grid + 1);
        for (int j = 0; j < grid; ++j) {
            for (int i = 0; i < grid; ++i) {
                const auto a = base + static_cast<std::uint32_t>(j) * stride + static_cast<std::uint32_t>(i);
                const auto b = a + 1, c = a + stride, d = c + 1;
                idx.insert(idx.end(), {a, b, d, a, d, c});
            }
        }
    };
    add_wall({-3.0F, 0.0F, -1.4F}, {6.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 2.8F});
    add_wall({-3.0F, 2.4F, -1.4F}, {6.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 2.8F});
    add_wall({-3.0F, 0.0F, -1.4F}, {0.0F, 2.4F, 0.0F}, {0.0F, 0.0F, 2.8F});
    add_wall({-3.0F, 0.0F, -1.4F}, {6.0F, 0.0F, 0.0F}, {0.0F, 2.4F, 0.0F});
    add_wall({-9.0F, 1.4F, -0.4F}, {6.0F, 0.0F, 0.0F}, {0.0F, 0.8F, 0.8F});
    add_wall({-5.0F, 3.4F, -5.0F}, {10.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 10.0F});
}

static NSString* const kRtShaderSource = @R"(
#include <metal_stdlib>
#include <metal_raytracing>
using namespace metal;
using namespace metal::raytracing;

struct RtRayIn { float fx, fy, fz, max_len; float dx, dy, dz; uint pad; };
struct RtRayOut { float part; float px, py, pz; uint hit; uint pad2[3]; };

kernel void NativeMetalRays(
    primitive_acceleration_structure accel [[buffer(0)]],
    device const RtRayIn* rays [[buffer(1)]],
    device RtRayOut* outs [[buffer(2)]],
    constant uint& count [[buffer(3)]],
    uint gid [[thread_position_in_grid]]) {
    if (gid >= count) return;
    RtRayIn r = rays[gid];
    ray rt_ray;
    rt_ray.origin = float3(r.fx, r.fy, r.fz);
    rt_ray.direction = float3(r.dx, r.dy, r.dz);
    rt_ray.min_distance = 0.0f;
    rt_ray.max_distance = r.max_len;
    intersector<triangle_data> inter;
    inter.assume_geometry_type(geometry_type::triangle);
    inter.accept_any_intersection(false);
    inter.set_triangle_cull_mode(triangle_cull_mode::none);
    auto res = inter.intersect(rt_ray, accel);
    RtRayOut o = {0.0f, 0.0f, 0.0f, 0.0f, 0u, {0, 0, 0}};
    if (res.type != intersection_type::none) {
        o.part = res.distance / r.max_len;
        o.hit = 1u;
    }
    outs[gid] = o;
}
)";

// Metal 4 Neural Accelerator (16x16x16 MMA via matmul2d) vs scalar GPU ALU for batched broadphase
// distance-matrix screening: C(M x N) = A(M x K) * B(K x N) where K=16 packs 3D spheres / OBB planes.
static NSString* const kAiShaderSource = @R"(
#include <metal_stdlib>
#include <metal_tensor>
#include <MetalPerformancePrimitives/MetalPerformancePrimitives.h>
using namespace metal;
using namespace mpp::tensor_ops;

kernel void AiBroadphaseMatmul(
    device half* A [[buffer(0)]],
    device half* B [[buffer(1)]],
    device float* C [[buffer(2)]],
    constant uint4& dims [[buffer(3)]],
    uint2 group [[threadgroup_position_in_grid]]) {
    using shape = dextents<int, 2>;
    const int M = int(dims.x), N = int(dims.y), K = int(dims.z);
    tensor<device half, shape, tensor_inline> ta(A, shape(K, M));
    tensor<device half, shape, tensor_inline> tb(B, shape(N, K));
    tensor<device float, shape, tensor_inline> tc(C, shape(N, M));
    constexpr auto desc = matmul2d_descriptor(64, 64, static_cast<int>(dynamic_extent));
    matmul2d<desc, execution_simdgroups<2>> op;
    auto sa = ta.slice(0, int(group.y) * 64);
    auto sb = tb.slice(int(group.x) * 64, 0);
    auto sc = tc.slice(int(group.x) * 64, int(group.y) * 64);
    op.run(sa, sb, sc);
}

kernel void ScalarBroadphaseMatmul(
    device const half* A [[buffer(0)]],
    device const half* B [[buffer(1)]],
    device float* C [[buffer(2)]],
    constant uint4& dims [[buffer(3)]],
    uint2 gid [[thread_position_in_grid]]) {
    const uint M = dims.x, N = dims.y, K = dims.z;
    if (gid.y >= M || gid.x >= N) return;
    float sum = 0.0f;
    for (uint k = 0; k < K; ++k) {
        sum += float(A[gid.y * K + k]) * float(B[k * N + gid.x]);
    }
    C[gid.y * N + gid.x] = sum;
}
)";

struct alignas(16) RtRayIn {
    float fx, fy, fz, max_len;
    float dx, dy, dz;
    std::uint32_t pad;
};
struct alignas(16) RtRayOut {
    float part;
    float px, py, pz;
    std::uint32_t hit;
    std::uint32_t pad2[3];
};

}  // namespace

int main(int argc, char** argv) {
    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (device == nil) {
            std::cerr << "No Metal device available\n";
            return 1;
        }
        std::cout << "Device: " << device.name.UTF8String
                  << " | RT=" << (device.supportsRaytracing ? "YES" : "NO")
                  << " | Apple10(M5)=" << ([device supportsFamily:MTLGPUFamilyApple10] ? "YES" : "NO")
                  << "\n\n";

        const int grid = argc > 1 ? std::stoi(argv[1]) : 20;  // 20 -> 4800 tris, 50 -> 30000 tris
        std::vector<Real3> pts;
        std::vector<std::uint32_t> idx;
        build_mesh(pts, idx, grid);
        const std::size_t tri_count = idx.size() / 3;

        // 1. Build CPU SAH BVH
        Catalogue cat;
        const auto t_bvh0 = std::chrono::steady_clock::now();
        static_cast<void>(cat.add_mesh(ShapeId{1}, pts, idx));
        const double bvh_build_ms =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t_bvh0).count();
        const auto* shape = cat.find(ShapeId{1});
        const auto* hdr = cat.find_mesh(ShapeId{1});
        const Real3 mid = hdr->middle;

        // 2. Build Native Metal Hardware RT Acceleration Structure
        id<MTLCommandQueue> queue = [device newCommandQueue];
        std::vector<float> shifted_pts;
        shifted_pts.reserve(pts.size() * 3);
        for (const auto& p : pts) {
            shifted_pts.push_back(p.x - mid.x);
            shifted_pts.push_back(p.y - mid.y);
            shifted_pts.push_back(p.z - mid.z);
        }
        id<MTLBuffer> vbuf = [device newBufferWithBytes:shifted_pts.data()
                                                 length:shifted_pts.size() * sizeof(float)
                                                options:MTLResourceStorageModeShared];
        id<MTLBuffer> ibuf = [device newBufferWithBytes:idx.data()
                                                 length:idx.size() * sizeof(std::uint32_t)
                                                options:MTLResourceStorageModeShared];

        MTLAccelerationStructureTriangleGeometryDescriptor* gdesc =
            [MTLAccelerationStructureTriangleGeometryDescriptor descriptor];
        gdesc.vertexBuffer = vbuf;
        gdesc.vertexStride = 3 * sizeof(float);
        gdesc.indexBuffer = ibuf;
        gdesc.indexType = MTLIndexTypeUInt32;
        gdesc.triangleCount = tri_count;

        MTLPrimitiveAccelerationStructureDescriptor* adesc =
            [MTLPrimitiveAccelerationStructureDescriptor descriptor];
        adesc.geometryDescriptors = @[ gdesc ];

        const MTLAccelerationStructureSizes sizes = [device accelerationStructureSizesWithDescriptor:adesc];
        id<MTLAccelerationStructure> accel =
            [device newAccelerationStructureWithSize:sizes.accelerationStructureSize];
        id<MTLBuffer> scratch = [device newBufferWithLength:sizes.buildScratchBufferSize
                                                    options:MTLResourceStorageModePrivate];

        const auto t_rtb0 = std::chrono::steady_clock::now();
        id<MTLCommandBuffer> bcb = [queue commandBuffer];
        id<MTLAccelerationStructureCommandEncoder> aenc = [bcb accelerationStructureCommandEncoder];
        [aenc buildAccelerationStructure:accel descriptor:adesc scratchBuffer:scratch scratchBufferOffset:0];
        [aenc endEncoding];
        [bcb commit];
        [bcb waitUntilCompleted];
        const double rt_build_wall_ms =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t_rtb0).count();
        const double rt_build_gpu_ms = (bcb.GPUEndTime - bcb.GPUStartTime) * 1000.0;

        std::cout << "=== EXPERIMENT 1: RAY TRACING (" << tri_count << " triangles) ===\n";
        std::cout << "Build time:  CPU SAH BVH = " << std::fixed << std::setprecision(3) << bvh_build_ms
                  << " ms (" << (cat.meshes().nodes.size() * 32 + cat.meshes().triangles.size() * 64) / 1024
                  << " KiB) | Native Metal RT AS = " << rt_build_wall_ms << " ms wall, "
                  << rt_build_gpu_ms << " ms GPU (" << sizes.accelerationStructureSize / 1024 << " KiB)\n\n";

        // Compile Native Metal RT shader
        NSError* err = nil;
        MTLCompileOptions* rt_opts = [MTLCompileOptions new];
        rt_opts.languageVersion = MTLLanguageVersion3_1;
        id<MTLLibrary> rt_lib = [device newLibraryWithSource:kRtShaderSource options:rt_opts error:&err];
        if (rt_lib == nil) {
            std::cerr << "RT shader compile failed: " << err.localizedDescription.UTF8String << "\n";
            return 1;
        }
        id<MTLComputePipelineState> rt_pipe =
            [device newComputePipelineStateWithFunction:[rt_lib newFunctionWithName:@"NativeMetalRays"]
                                                  error:&err];

        // Custom Metal Compute SAH BVH (Loom MetalChip)
        MetalChip chip{"projects/VWPhysics/src/Backends/Loom"};
        ChipMeshContacts compute_bvh;
        const bool compute_ok = compute_bvh.load(chip);

        std::mt19937 rng{42};
        std::uniform_real_distribution<float> rx(-11.0F, 6.0F), ry(-1.0F, 5.0F), rz(-6.0F, 6.0F);
        std::uniform_real_distribution<float> rd(-1.0F, 1.0F);
        const unsigned threads = std::max(1U, std::thread::hardware_concurrency());

        std::cout << std::left << std::setw(10) << "Rays"
                  << std::setw(14) << "CPU 1T (ms)"
                  << std::setw(14) << "CPU MT (ms)"
                  << std::setw(24) << "Compute BVH wall/GPU"
                  << std::setw(24) << "Native RT wall/GPU"
                  << "RT mismatch\n";
        std::cout << std::string(96, '-') << "\n";

        for (const std::size_t n : {256UL, 1024UL, 8192UL, 32768UL, 262144UL}) {
            std::vector<MeshRayWork> rays(n);
            std::vector<RtRayIn> rt_in(n);
            for (std::size_t i = 0; i < n; ++i) {
                Real3 f{rx(rng), ry(rng), rz(rng)};
                Real3 w{rd(rng), rd(rng), rd(rng)};
                float len = std::max(w.length(), 1e-3F);
                w = w * (18.0F / len);
                rays[i] = {*shape, Turn{}, f, 0.0F, w, 0.0F};
                Real3 dir = w * (1.0F / 18.0F);
                rt_in[i] = {f.x, f.y, f.z, 18.0F, dir.x, dir.y, dir.z, 0};
            }
            // CPU 1T
            std::vector<MeshRayOut> cpu_r(n);
            const auto c0 = std::chrono::steady_clock::now();
            for (std::size_t i = 0; i < n; ++i) {
                if (const auto h = ShapeRay::cast(*shape, cat.hulls(), Turn{}, {rays[i].from, rays[i].way}, cat.meshes())) {
                    cpu_r[i] = {h->part, h->normal, 1U, {}};
                }
            }
            const double cpu1_ms =
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - c0).count();

            // CPU MT
            const auto cm0 = std::chrono::steady_clock::now();
            std::vector<std::thread> pool;
            const std::size_t chunk = (n + threads - 1) / threads;
            for (unsigned t = 0; t < threads; ++t) {
                const std::size_t s = t * chunk, e = std::min(n, s + chunk);
                if (s < e) {
                    pool.emplace_back([&, s, e] {
                        for (std::size_t i = s; i < e; ++i) {
                            if (const auto h = ShapeRay::cast(*shape, cat.hulls(), Turn{}, {rays[i].from, rays[i].way}, cat.meshes())) {
                                cpu_r[i] = {h->part, h->normal, 1U, {}};
                            }
                        }
                    });
                }
            }
            for (auto& th : pool) th.join();
            const double cpum_ms =
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - cm0).count();

            // Custom Metal Compute BVH
            std::vector<MeshRayOut> comp_r(n);
            double comp_wall = 0.0, comp_gpu = 0.0;
            constexpr int kRuns = 20;
            if (compute_ok) {
                static_cast<void>(compute_bvh.run_rays(chip, cat.meshes(), rays, comp_r));
                for (int r = 0; r < kRuns; ++r) {
                    const auto t0 = std::chrono::steady_clock::now();
                    static_cast<void>(compute_bvh.run_rays(chip, cat.meshes(), rays, comp_r));
                    comp_wall += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
                    comp_gpu += chip.milliseconds();
                }
                comp_wall /= kRuns;
                comp_gpu /= kRuns;
            }

            // Native Metal Hardware Ray Tracing
            id<MTLBuffer> rbuf = [device newBufferWithBytes:rt_in.data()
                                                     length:n * sizeof(RtRayIn)
                                                    options:MTLResourceStorageModeShared];
            id<MTLBuffer> obuf = [device newBufferWithLength:n * sizeof(RtRayOut)
                                                     options:MTLResourceStorageModeShared];
            const std::uint32_t cnt = static_cast<std::uint32_t>(n);
            auto run_rt = [&]() -> std::pair<double, double> {
                const auto t0 = std::chrono::steady_clock::now();
                id<MTLCommandBuffer> cb = [queue commandBuffer];
                id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
                [enc setComputePipelineState:rt_pipe];
                [enc setAccelerationStructure:accel atBufferIndex:0];
                [enc setBuffer:rbuf offset:0 atIndex:1];
                [enc setBuffer:obuf offset:0 atIndex:2];
                [enc setBytes:&cnt length:sizeof(cnt) atIndex:3];
                [enc dispatchThreads:MTLSizeMake(n, 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
                [enc endEncoding];
                [cb commit];
                [cb waitUntilCompleted];
                const double w = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
                const double g = (cb.GPUEndTime - cb.GPUStartTime) * 1000.0;
                return {w, g};
            };
            static_cast<void>(run_rt());  // warm up
            double rt_wall = 0.0, rt_gpu = 0.0;
            for (int r = 0; r < kRuns; ++r) {
                auto [w, g] = run_rt();
                rt_wall += w;
                rt_gpu += g;
            }
            rt_wall /= kRuns;
            rt_gpu /= kRuns;

            const auto* rt_out = static_cast<const RtRayOut*>(obuf.contents);
            int mism = 0;
            for (std::size_t i = 0; i < n; ++i) {
                if (rt_out[i].hit != cpu_r[i].hit ||
                    (rt_out[i].hit && std::fabs(rt_out[i].part - cpu_r[i].part) > 1e-3F)) {
                    ++mism;
                }
            }
            std::ostringstream cstr, rstr;
            cstr << std::fixed << std::setprecision(3) << comp_wall << " / " << comp_gpu << " ms";
            rstr << std::fixed << std::setprecision(3) << rt_wall << " / " << rt_gpu << " ms";
            std::cout << std::left << std::setw(10) << n
                      << std::setw(14) << cpu1_ms
                      << std::setw(14) << cpum_ms
                      << std::setw(24) << cstr.str()
                      << std::setw(24) << rstr.str()
                      << mism << "\n";
        }

        // === EXPERIMENT 2: M5 NEURAL ACCELERATOR (AI CORES) vs SCALAR GPU ALU ===
        std::cout << "\n=== EXPERIMENT 2: M5 NEURAL ACCELERATOR (AI CORES matmul2d) vs SCALAR GPU ALU ===\n";
        MTLCompileOptions* ai_opts = [MTLCompileOptions new];
        ai_opts.languageVersion = MTLLanguageVersion4_0;
        id<MTLLibrary> ai_lib = [device newLibraryWithSource:kAiShaderSource options:ai_opts error:&err];
        if (ai_lib == nil) {
            std::cout << "Metal 4.0 AI Core shader compile unavailable: "
                      << (err ? err.localizedDescription.UTF8String : "unknown") << "\n";
        } else {
            id<MTLComputePipelineState> ai_pipe =
                [device newComputePipelineStateWithFunction:[ai_lib newFunctionWithName:@"AiBroadphaseMatmul"] error:&err];
            id<MTLComputePipelineState> sc_pipe =
                [device newComputePipelineStateWithFunction:[ai_lib newFunctionWithName:@"ScalarBroadphaseMatmul"] error:&err];
            std::cout << std::left << std::setw(22) << "Matrix (MxNxK)"
                      << std::setw(24) << "Scalar GPU wall/GPU"
                      << std::setw(24) << "AI Core wall/GPU"
                      << "Speedup / TFLOP/s\n";
            std::cout << std::string(90, '-') << "\n";
            for (const std::uint32_t dim : {256U, 512U, 1024U, 2048U}) {
                const std::uint32_t M = dim, N = dim, K = 64U;
                id<MTLBuffer> bA = [device newBufferWithLength:M * K * 2 options:MTLResourceStorageModeShared];
                id<MTLBuffer> bB = [device newBufferWithLength:K * N * 2 options:MTLResourceStorageModeShared];
                id<MTLBuffer> bC = [device newBufferWithLength:M * N * 4 options:MTLResourceStorageModeShared];
                const std::uint32_t dims[4] = {M, N, K, 0};

                auto bench_mm = [&](id<MTLComputePipelineState> pipe, bool is_ai) -> std::pair<double, double> {
                    auto run_once = [&]() -> std::pair<double, double> {
                        const auto t0 = std::chrono::steady_clock::now();
                        id<MTLCommandBuffer> cb = [queue commandBuffer];
                        id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
                        [enc setComputePipelineState:pipe];
                        [enc setBuffer:bA offset:0 atIndex:0];
                        [enc setBuffer:bB offset:0 atIndex:1];
                        [enc setBuffer:bC offset:0 atIndex:2];
                        [enc setBytes:dims length:sizeof(dims) atIndex:3];
                        if (is_ai) {
                            [enc dispatchThreadgroups:MTLSizeMake(N / 64, M / 64, 1)
                                threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
                        } else {
                            [enc dispatchThreads:MTLSizeMake(N, M, 1)
                           threadsPerThreadgroup:MTLSizeMake(16, 16, 1)];
                        }
                        [enc endEncoding];
                        [cb commit];
                        [cb waitUntilCompleted];
                        return {std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(),
                                (cb.GPUEndTime - cb.GPUStartTime) * 1000.0};
                    };
                    static_cast<void>(run_once());
                    double w = 0, g = 0;
                    for (int r = 0; r < 20; ++r) { auto [rw, rg] = run_once(); w += rw; g += rg; }
                    return {w / 20.0, g / 20.0};
                };
                auto [sw, sg] = bench_mm(sc_pipe, false);
                auto [aw, ag] = bench_mm(ai_pipe, true);
                const double flops = 2.0 * M * N * K;
                const double tflops = (flops / (ag * 1e-3)) / 1e12;
                std::ostringstream dstr, sstr, astr;
                dstr << M << "x" << N << "x" << K;
                sstr << std::fixed << std::setprecision(3) << sw << " / " << sg << " ms";
                astr << std::fixed << std::setprecision(3) << aw << " / " << ag << " ms";
                std::cout << std::left << std::setw(22) << dstr.str()
                          << std::setw(24) << sstr.str()
                          << std::setw(24) << astr.str()
                          << std::fixed << std::setprecision(2) << (sg / std::max(ag, 1e-6)) << "x ("
                          << tflops << " TFLOP/s)\n";
            }
        }
    }
    return 0;
}
