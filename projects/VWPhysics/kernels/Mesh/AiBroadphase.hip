#include <hip/hip_runtime.h>
#include <hip/hip_fp16.h>
#include <cstdint>

using half8_t = _Float16 __attribute__((ext_vector_type(8)));
using half16_t = _Float16 __attribute__((ext_vector_type(16)));
using float8_t = float __attribute__((ext_vector_type(8)));

/// AMD RDNA3.5 (gfx1151) / RDNA4 (gfx1201) AI Matrix Core (WMMA 16x16x16 f16->f32) broadphase kernel.
/// Computes one 16x16 tile of C(M x N) = A(M x K) * B(K x N) per Wave32 using dedicated WMMA units.
extern "C" __global__ __launch_bounds__(32) void AiBroadphaseWmma(
    const _Float16* __restrict__ A, const _Float16* __restrict__ B, float* __restrict__ C,
    const std::uint32_t* __restrict__ dims) {
    const std::uint32_t M = dims[0], N = dims[1], K = dims[2];
    const std::uint32_t lane = __builtin_amdgcn_workitem_id_x();
    const std::uint32_t tile_n = __builtin_amdgcn_workgroup_id_x() * 16U;
    const std::uint32_t tile_m = __builtin_amdgcn_workgroup_id_y() * 16U;
    if (tile_m >= M || tile_n >= N) return;

    float8_t acc = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    const std::uint32_t half_lane = lane >> 4U;
    const std::uint32_t row_a = tile_m + (lane & 15U);
    const std::uint32_t col_b = tile_n + (lane & 15U);
    for (std::uint32_t k0 = 0; k0 < K; k0 += 16U) {
#if defined(__gfx1201__) || defined(__gfx1200__)
        half8_t fa{};
        half8_t fb{};
        const std::uint32_t kbase = k0 + half_lane * 8U;
        for (std::uint32_t i = 0; i < 8U; ++i) {
            fa[i] = (row_a < M && kbase + i < K) ? A[row_a * K + (kbase + i)] : static_cast<_Float16>(0.0f);
            fb[i] = (col_b < N && kbase + i < K) ? B[(kbase + i) * N + col_b] : static_cast<_Float16>(0.0f);
        }
        acc = __builtin_amdgcn_wmma_f32_16x16x16_f16_w32_gfx12(fa, fb, acc);
#else
        half16_t fa{};
        half16_t fb{};
        for (std::uint32_t i = 0; i < 16U; ++i) {
            fa[i] = (row_a < M && k0 + i < K) ? A[row_a * K + (k0 + i)] : static_cast<_Float16>(0.0f);
            fb[i] = (col_b < N && k0 + i < K) ? B[(k0 + i) * N + col_b] : static_cast<_Float16>(0.0f);
        }
        acc = __builtin_amdgcn_wmma_f32_16x16x16_f16_w32(fa, fb, acc);
#endif
    }
    for (std::uint32_t i = 0; i < 8U; ++i) {
        const std::uint32_t r = tile_m + i * 2U + half_lane;
        const std::uint32_t c = tile_n + (lane & 15U);
        if (r < M && c < N) {
            C[r * N + c] = acc[i];
        }
    }
}
