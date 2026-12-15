#include <VWPhysics/Stages/WorkloadPlanner.hpp>

#include <algorithm>

namespace vw::physics {
namespace {

constexpr float kGpuHighPressure = 0.75F;
constexpr float kCpuHighPressure = 0.55F;
constexpr float kMultiGpuSwitchMargin = 0.15F;

}  // namespace

WorkloadPlanner::WorkloadPlanner(ComputeCapabilities caps)
    : caps_(caps),
      active_gpu_(caps.has_gpu_compute ? caps.primary_gpu : BackEndId::Processor) {}

BackEndId WorkloadPlanner::update(const DeviceLoad& load) {
    const float budget = std::max(load.budget_ms, 1.0F);
    const float r_ratio = std::clamp(load.render_gpu_ms / budget, 0.0F, 2.0F);
    const float c_ratio = std::clamp(load.cpu_step_ms / budget, 0.0F, 2.0F);
    if (!initialized_) {
        render_ratio_ = r_ratio;
        cpu_ratio_ = c_ratio;
        initialized_ = true;
    } else {
        render_ratio_ = render_ratio_ + kAlpha * (r_ratio - render_ratio_);
        cpu_ratio_ = cpu_ratio_ + kAlpha * (c_ratio - cpu_ratio_);
    }
    ai_busy_ = load.ai_cores_busy;

    if (!caps_.has_gpu_compute || caps_.primary_gpu == BackEndId::Processor) {
        active_gpu_ = BackEndId::Processor;
        return active_gpu_;
    }
    if (caps_.secondary_gpu != BackEndId::Processor &&
        caps_.secondary_gpu != caps_.primary_gpu) {
        const bool on_secondary = active_gpu_ == caps_.secondary_gpu;
        if (!on_secondary && load.primary_gpu_busy > load.secondary_gpu_busy + kMultiGpuSwitchMargin) {
            active_gpu_ = caps_.secondary_gpu;
        } else if (on_secondary &&
                   load.secondary_gpu_busy > load.primary_gpu_busy + kMultiGpuSwitchMargin) {
            active_gpu_ = caps_.primary_gpu;
        }
    } else {
        active_gpu_ = caps_.primary_gpu;
    }
    return active_gpu_;
}

ComputeUnit WorkloadPlanner::choose_rays(std::size_t ray_count) {
    if (!caps_.has_gpu_ray_tracing && !caps_.has_gpu_compute) {
        rays_on_gpu_ = false;
        return ComputeUnit::Cpu;
    }
    const std::size_t go = cpu_ratio_ > kCpuHighPressure ? kRayGpuMin / 2 : kRayGpuMin;
    const std::size_t back = cpu_ratio_ > kCpuHighPressure ? kRayGpuBack / 2 : kRayGpuBack;
    rays_on_gpu_ = rays_on_gpu_ ? ray_count >= back : ray_count >= go;
    if (!rays_on_gpu_) {
        return ComputeUnit::Cpu;
    }
    // Dedicated RT hardware runs independently of shader ALUs, so prefer it even under render load.
    if (caps_.has_gpu_ray_tracing) {
        return ComputeUnit::GpuRayTracing;
    }
    if (render_ratio_ > kGpuHighPressure) {
        return ComputeUnit::Cpu;
    }
    return ComputeUnit::GpuCompute;
}

ComputeUnit WorkloadPlanner::choose_broadphase(std::size_t active_bodies) {
    const std::size_t go = cpu_ratio_ > kCpuHighPressure ? kAiBroadphaseMin / 2 : kAiBroadphaseMin;
    const std::size_t back =
        cpu_ratio_ > kCpuHighPressure ? kAiBroadphaseBack / 2 : kAiBroadphaseBack;
    if (caps_.has_gpu_ai_cores && !ai_busy_) {
        broadphase_on_ai_ = broadphase_on_ai_ ? active_bodies >= back : active_bodies >= go;
        if (broadphase_on_ai_) {
            return ComputeUnit::GpuAiCores;
        }
    } else {
        broadphase_on_ai_ = false;
    }
    if (caps_.has_gpu_compute && render_ratio_ <= kGpuHighPressure && active_bodies >= go * 2) {
        return ComputeUnit::GpuCompute;
    }
    return ComputeUnit::Cpu;
}

ComputeUnit WorkloadPlanner::choose_mesh_contacts(std::size_t mesh_pair_count) {
    if (!caps_.has_gpu_compute || active_gpu_ == BackEndId::Processor) {
        contacts_on_gpu_ = false;
        return ComputeUnit::Cpu;
    }
    std::size_t go = kMeshContactsNormalGo;
    if (render_ratio_ > kGpuHighPressure) {
        go = kMeshContactsGpuStressedGo;
    } else if (cpu_ratio_ > kCpuHighPressure) {
        go = kMeshContactsCpuStressedGo;
    }
    const std::size_t back = (go * 3U) / 4U;
    contacts_on_gpu_ = contacts_on_gpu_ ? mesh_pair_count >= back : mesh_pair_count >= go;
    return contacts_on_gpu_ ? ComputeUnit::GpuCompute : ComputeUnit::Cpu;
}

void WorkloadPlanner::adapt_plan(StagePlan& plan, const DeviceLoad& load) {
    const BackEndId gpu = update(load);
    plan.leave_to_processor(StageId::PairContacts);
    plan.leave_to_processor(StageId::Solver);
    if (gpu == BackEndId::Processor) {
        return;
    }
    const bool gpu_busy = render_ratio_ > kGpuHighPressure;
    const bool cpu_busy = cpu_ratio_ > kCpuHighPressure;

    if (!gpu_busy) {
        const std::size_t contact_go =
            cpu_busy ? kMeshContactsCpuStressedGo : kMeshContactsNormalGo;
        plan.let_help(StageId::PairContacts, {.from = gpu,
                                              .part = 1.0F,
                                              .go_above = contact_go,
                                              .back_below = (contact_go * 3U) / 4U});
        const std::size_t solver_go = cpu_busy ? kSolverGpuCpuStressedGo : kSolverGpuNormalGo;
        plan.let_help(StageId::Solver, {.from = gpu,
                                        .part = 1.0F,
                                        .go_above = solver_go,
                                        .back_below = (solver_go * 3U) / 4U});
    } else if (cpu_busy) {
        // Both CPU and GPU are busy: split work 50/50 only on very heavy scenes.
        plan.let_help(StageId::PairContacts, {.from = gpu,
                                              .part = 0.5F,
                                              .go_above = kMeshContactsGpuStressedGo,
                                              .back_below = (kMeshContactsGpuStressedGo * 3U) / 4U});
    }
}

}  // namespace vw::physics
