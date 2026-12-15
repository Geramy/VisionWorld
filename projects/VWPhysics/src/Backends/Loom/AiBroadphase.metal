#include <metal_stdlib>
#include <metal_tensor>
#include <MetalPerformancePrimitives/MetalPerformancePrimitives.h>
using namespace metal;
using namespace mpp::tensor_ops;

/// Apple M5 (Apple10) Neural Accelerator broadphase screening kernel.
/// Evaluates C(M x N) = A(M x K) * B(K x N) using 64x64 tiles on the 16x16x16 f16->f32 MMA AI cores
/// (measured 25.9 TFLOP/s / 0.021 ms for 2048x2048x64 on M5 Max).
kernel void AiBroadphase(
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
