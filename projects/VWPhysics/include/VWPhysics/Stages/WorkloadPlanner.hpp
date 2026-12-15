#pragma once

#include <VWPhysics/Stages/IBackEnd.hpp>
#include <VWPhysics/Stages/StagePlan.hpp>

#include <cstddef>
#include <cstdint>

namespace vw::physics {

/// Hardware execution unit targeted by the adaptive physics scheduler.
enum class ComputeUnit : std::uint8_t {
    Cpu = 0,            ///< Multi-core CPU (lowest latency for small batches / busy GPU).
    GpuCompute = 1,     ///< GPU scalar/vector compute ALUs (Metal / AMD gfx1151 / gfx1201).
    GpuAiCores = 2,     ///< GPU matrix / AI cores (Apple M5 Neural Accelerators / AMD WMMA).
    GpuRayTracing = 3,  ///< Dedicated hardware ray-tracing cores (Apple Silicon Metal RT).
};

/// Static capabilities probed once at startup for a client device or server host.
struct ComputeCapabilities {
    BackEndId primary_gpu = BackEndId::Processor;
    BackEndId secondary_gpu = BackEndId::Processor;
    bool has_gpu_compute = false;
    bool has_gpu_ai_cores = false;
    bool has_gpu_ray_tracing = false;
    std::uint32_t cpu_threads = 1;
};

/// Live per-frame / per-tick load telemetry fed into `WorkloadPlanner` on client or server.
struct DeviceLoad {
    /// Target budget (client: 11.1 ms @ 90 Hz Vision Pro; server: 33.3 ms @ 30 Hz tick).
    float budget_ms = 11.1F;
    /// Graphics rendering time on the primary GPU (0 on headless server).
    float render_gpu_ms = 0.0F;
    /// CPU time spent in physics / world tick on the previous step.
    float cpu_step_ms = 0.0F;
    /// Primary GPU compute utilization [0..1] (e.g. external compute or rendering).
    float primary_gpu_busy = 0.0F;
    /// Secondary GPU utilization [0..1] on multi-GPU servers (e.g. gfx1151 + gfx1201).
    float secondary_gpu_busy = 0.0F;
    /// True when local AI inference / speech is actively saturating the AI cores.
    bool ai_cores_busy = false;
};

/// Workload-aware adaptive scheduler for both client devices and servers.
/// Smooths live CPU/GPU/AI telemetry with hysteresis and switches physics stages across
/// CPU, GPU compute, GPU AI cores, and GPU RT cores without frame-to-frame thrashing.
class WorkloadPlanner {
public:
    /// Measured crossover points from M5 Max + AMD gfx1151/gfx1201 benchmarks.
    static constexpr std::size_t kRayGpuMin = 2'048;
    static constexpr std::size_t kRayGpuBack = 1'536;
    static constexpr std::size_t kAiBroadphaseMin = 256;
    static constexpr std::size_t kAiBroadphaseBack = 192;
    static constexpr std::size_t kMeshContactsNormalGo = 256;
    static constexpr std::size_t kMeshContactsCpuStressedGo = 64;
    static constexpr std::size_t kMeshContactsGpuStressedGo = 2'048;
    static constexpr std::size_t kSolverGpuNormalGo = 512;
    static constexpr std::size_t kSolverGpuCpuStressedGo = 128;

    explicit WorkloadPlanner(ComputeCapabilities caps = {});

    /// Updates smoothed load metrics and returns the active GPU backend for this step
    /// (on multi-GPU servers with both gfx1151 and gfx1201, picks the less loaded GPU).
    [[nodiscard]] BackEndId update(const DeviceLoad& load);

    /// Picks CPU vs Metal Hardware RT vs GPU Compute for a batch of mesh raycasts.
    [[nodiscard]] ComputeUnit choose_rays(std::size_t ray_count);

    /// Picks CPU vs GPU AI/Matrix Cores vs GPU Compute for dense broadphase screening.
    [[nodiscard]] ComputeUnit choose_broadphase(std::size_t active_bodies);

    /// Picks CPU vs GPU Compute for triangle-mesh narrowphase contacts.
    [[nodiscard]] ComputeUnit choose_mesh_contacts(std::size_t mesh_pair_count);

    /// Rewrites `plan` for `PairContacts` and `Solver` using current load & chosen GPU.
    void adapt_plan(StagePlan& plan, const DeviceLoad& load);

    [[nodiscard]] const ComputeCapabilities& capabilities() const { return caps_; }
    [[nodiscard]] BackEndId active_gpu() const { return active_gpu_; }
    [[nodiscard]] float smoothed_render_ratio() const { return render_ratio_; }
    [[nodiscard]] float smoothed_cpu_ratio() const { return cpu_ratio_; }

private:
    static constexpr float kAlpha = 0.25F;

    ComputeCapabilities caps_{};
    BackEndId active_gpu_ = BackEndId::Processor;
    float render_ratio_ = 0.0F;
    float cpu_ratio_ = 0.0F;
    bool ai_busy_ = false;
    bool rays_on_gpu_ = false;
    bool broadphase_on_ai_ = false;
    bool contacts_on_gpu_ = false;
    bool initialized_ = false;
};

}  // namespace vw::physics
