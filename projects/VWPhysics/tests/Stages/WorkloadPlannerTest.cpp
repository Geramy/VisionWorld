#include <VWPhysics/Stages/WorkloadPlanner.hpp>

#include <gtest/gtest.h>

namespace vw::physics {
namespace {

TEST(WorkloadPlannerTest, PicksCpuForSmallBatchesAndAutoOffloadsToRtAndAiCoresAtScale) {
    WorkloadPlanner planner({.primary_gpu = BackEndId::LoomApple10,
                             .has_gpu_compute = true,
                             .has_gpu_ai_cores = true,
                             .has_gpu_ray_tracing = true,
                             .cpu_threads = 16});

    static_cast<void>(planner.update({.budget_ms = 11.1F, .render_gpu_ms = 4.0F, .cpu_step_ms = 2.0F}));

    // Small batches stay on CPU to avoid ~0.18 ms GPU dispatch latency.
    EXPECT_EQ(planner.choose_rays(256), ComputeUnit::Cpu);
    EXPECT_EQ(planner.choose_broadphase(64), ComputeUnit::Cpu);
    EXPECT_EQ(planner.choose_mesh_contacts(32), ComputeUnit::Cpu);

    // Large batches automatically engage dedicated RT cores, AI cores, and GPU compute.
    EXPECT_EQ(planner.choose_rays(4'096), ComputeUnit::GpuRayTracing);
    EXPECT_EQ(planner.choose_broadphase(512), ComputeUnit::GpuAiCores);
    EXPECT_EQ(planner.choose_mesh_contacts(512), ComputeUnit::GpuCompute);
}

TEST(WorkloadPlannerTest, ProtectsRenderFrameRateWhenGpuIsBusyAndFallsBackWhenAiCoresBusy) {
    WorkloadPlanner planner({.primary_gpu = BackEndId::LoomApple10,
                             .has_gpu_compute = true,
                             .has_gpu_ai_cores = true,
                             .has_gpu_ray_tracing = true,
                             .cpu_threads = 16});
    StagePlan plan;

    // Simulate Vision Pro heavy graphics pass (> 75% of 11.1 ms frame budget) + AI speech running.
    const DeviceLoad heavy_gpu{.budget_ms = 11.1F,
                               .render_gpu_ms = 9.5F,
                               .cpu_step_ms = 2.0F,
                               .ai_cores_busy = true};
    planner.adapt_plan(plan, heavy_gpu);

    // Non-RT compute sheds back to CPU to avoid frame drops, while dedicated RT cores still work.
    EXPECT_EQ(planner.choose_mesh_contacts(512), ComputeUnit::Cpu);
    EXPECT_EQ(planner.choose_broadphase(512), ComputeUnit::Cpu);
    EXPECT_EQ(planner.choose_rays(8'192), ComputeUnit::GpuRayTracing);
    EXPECT_EQ(plan.units_for(StageId::PairContacts, BackEndId::LoomApple10, 512), 0U);
}

TEST(WorkloadPlannerTest, MultiGpuServerBalancesBetweenGfx1151AndGfx1201ByLiveLoad) {
    WorkloadPlanner server({.primary_gpu = BackEndId::LoomGfx1151,
                            .secondary_gpu = BackEndId::LoomGfx1201,
                            .has_gpu_compute = true,
                            .has_gpu_ai_cores = true,
                            .has_gpu_ray_tracing = false,
                            .cpu_threads = 32});
    StagePlan plan;

    // Start on low-latency shared-memory iGPU (gfx1151).
    server.adapt_plan(plan, {.budget_ms = 33.3F, .cpu_step_ms = 22.0F, .primary_gpu_busy = 0.1F, .secondary_gpu_busy = 0.1F});
    EXPECT_EQ(server.active_gpu(), BackEndId::LoomGfx1151);
    EXPECT_GT(plan.units_for(StageId::PairContacts, BackEndId::LoomGfx1151, 200), 0U);

    // When gfx1151 becomes busy (e.g. local AI / other work), automatically fail over to gfx1201!
    server.adapt_plan(plan, {.budget_ms = 33.3F, .cpu_step_ms = 22.0F, .primary_gpu_busy = 0.85F, .secondary_gpu_busy = 0.15F});
    EXPECT_EQ(server.active_gpu(), BackEndId::LoomGfx1201);
    EXPECT_GT(plan.units_for(StageId::PairContacts, BackEndId::LoomGfx1201, 200), 0U);
}

}  // namespace
}  // namespace vw::physics
