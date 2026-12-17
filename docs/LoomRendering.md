# How VisionWorld Renders with Loom (AMD & Apple Metal)

VisionWorld renders its 3D world with **pure GPU compute + hardware ray tracing** written in `.loom` — with **no rasterization pipeline on Loom** and **no Vulkan or HIP on AMD**. One shared C++20 CRTP renderer (`LoomWorldRenderer<Chip>`) drives both Apple Silicon and AMD GPUs through `IChip<Derived>`.

---

## 1. Architecture Overview

```mermaid
flowchart LR
    Scene["LoomScenePool<br/>(Transforms, Meshes, Terrain, Weather)"] --> Host["LoomWorldRenderer&lt;Chip&gt; (CRTP)"]
    Host -->|"Apple Silicon (apple10)"| Metal["MetalChip<br/>(.apple10.metallib + MTLAccelerationStructure)"]
    Host -->|"AMD RDNA 3.5 / 4 (gfx1151, gfx1201)"| AMD["AmdChip / AmdDriver<br/>(.hsaco via HSA AQL, zero Vulkan)"]
    Metal --> Blit["Zero-copy MTLSharedEvent -> LoomBlit.metal"]
    AMD --> VRAM["GDDR6 VRAM Framebuffer -> X11 / Headless"]
```

- **Shared scene & shaders:** [LoomWorldRenderer.hpp](../projects/VWLoomRender/include/VWLoomRender/Backend/LoomWorldRenderer.hpp), [LoomWorldTrace.loom](../projects/VWLoomRender/kernels/Trace/LoomWorldTrace.loom).
- **Prebuilt kernels:** All 42 active kernels (`14` `.apple10.metallib`, `14` `.gfx1151.hsaco`, `14` `.gfx1201.hsaco`, `1.1 MB` total) are precompiled with `loom-compile` (`Geramy/hrx-system:loom-exp`) and bundled into macOS/iOS/visionOS apps and Ubuntu/Windows desktop packages.

---

## 2. The 5-Pass Coherence Pipeline (Identical on Both GPUs)

Rather than tracing full BVH rays for every single pixel, Loom exploits screen-space coherence so ~73–89% of pixels never run a BVH traversal loop:

1. **Cached Clouds (`LoomBakeClouds`):** Bakes a `1024×1024` 2-layer periodic cirrus + cumulus + cloud-shadow map only when weather changes.
2. **Cached Sun Shadow Map (`LoomShadowDepth` / `*Rt`):** Traces a `2048×2048` packed-`u16` directional depth map only when geometry or sun direction changes.
3. **Coarse Pre-Z (`LoomPreZ` / `*Rt`):** Traces primary rays at `2×4`-pixel cell corners to identify each cell's object ID, terrain hit (`cell_has_terr` bit-31 skips terrain raymarching on solid interior cells), and depth bounds.
4. **Edge Split (`LoomFindEdges`):** Classifies every `2×4` cell into:
   - **Uniform interior** (all 4 corners match) → skips BVH completely.
   - **2-object edge** → sent to zero-BVH analytic resolver.
   - **Complex silhouette / mesh edge** → sent to exact per-pixel RT resolver.
5. **Concurrent Resolve & Shade (`Order::Beside`):** Runs three passes side-by-side on the GPU:
   - `LoomWorldTrace` *(loop-free)*: shades all uniform interior pixels directly (Atmosphere sky/haze, 2-layer clouds, Fresnel ocean, terrain biomes + `ground-detail` atlas, 4-tap PCF shadows, PBR specular/Fresnel).
   - `LoomEdge2Prim`: resolves simple 2-object edges without BVH traversal.
   - `LoomEdgeResolve` / `LoomEdgeResolveRt` / `LoomEdgeResolveAmdRt`: traces exact per-pixel hardware (or SW-BVH) rays **only** on complex edge cells, including UV-textured triangle meshes and smooth analytic primitives.

---

## 3. Metal vs. AMD Hardware RT Implementation

Both GPUs use **pure low-level Loom intrinsics** (`low.func.def ... asm { ... }` + `low.invoke`) — the compiler only emits the raw hardware instruction, while all scene layout and traversal live in `.loom`.

| Layer | Apple Silicon (`apple10`, M5) | AMD RDNA 3.5 (`gfx1151`) & RDNA 4 (`gfx1201`) |
|---|---|---|
| **Runtime / Dispatch** | `MetalChip` (Metal command buffer + `MTLFence` / `MTLSharedEvent`) | `AmdChip` + `AmdDriver` (direct ROCm/HSA AQL queues, zero Vulkan/HIP) |
| **Compiled Binary** | `.apple10.metallib` (Metal AIR) | `.gfx1151.hsaco` / `.gfx1201.hsaco` (AMDGPU ELF) |
| **Concurrency (`Order::Beside`)** | Concurrent Metal compute encoders | HSA Barrier-AND packets for parallel pass execution |
| **HW-RT Acceleration Structure** | Native `MTLAccelerationStructure` (TLAS + per-mesh BLAS via `MetalRtAccel`) | Greedy-SAH 4-wide BVH4 of 64 B `AmdBox16Node` (FP16) + 64 B `AmdTriNode` (`LoomAmdBvh4`) |
| **HW-RT Loom Intrinsic** | `metal.air.core` `rt_intersect_ray` (`air.intersect.instancing.triangle_data`) | `amdgpu.rdna3_5.core` / `amdgpu.rdna4.core` `image_bvh_intersect_ray_nsa` |
| **Traversal Model** | Fixed-function Metal RT unit traverses TLAS + BLAS in hardware (`0 B` workgroup stack) | `.loom` kernel drives a 20-slot bank-conflict-free LDS stack (`5,120 B`, zero VGPR spill) calling the Ray Accelerator instruction per 4-wide box or triangle |
| **SW-BVH Fallback** | Shared 32 B FP32 or 16 B quantized BVH (`LoomWorldTrace.loom`) | Same shared SW-BVH (or multi-threaded CPU `LoomSoftwareRenderer` when no GPU) |
| **Display Output** | Zero-copy GPU buffer read by `LoomBlit.metal` (0 CPU copies) | Direct GDDR6 VRAM framebuffer (`MemoryUse::OnlyChip`) copied to window surface |

- **Entry files:** [LoomMetalRtEntries.loom](../projects/VWLoomRender/kernels/Trace/LoomMetalRtEntries.loom), [LoomAmdRtEntries.loom](../projects/VWLoomRender/kernels/Trace/LoomAmdRtEntries.loom), [LoomRtSupport.hpp](../projects/VWLoomRender/include/VWLoomRender/Backend/LoomRtSupport.hpp), [LoomAmdBvh4.hpp](../projects/VWLoomRender/include/VWLoomRender/Scene/LoomAmdBvh4.hpp), [MetalRtAccel.hpp](../projects/VWPhysics/include/VWPhysics/Backends/Loom/MetalRtAccel.hpp).

---

## 4. Measured 1080p Performance & Parity

From `vw_loom_world_bench` (`1920×1080`, full visual parity, see [Costs.md](Costs.md)):

| GPU / Backend | Island (`10` inst, `6,047` tris) | Heavy Town (`152` inst) | Cross-GPU Visual Parity |
|---|---:|---:|---|
| **Apple M5 Max (`apple10`, Loom HW-RT)** | **0.274 ms** (`3,650 FPS`) | **0.330 ms** (`3,026 FPS`) | `PSNR 65.72 dB` vs AMD `gfx1201` (`MAE 0.0004/255`) |
| **AMD RDNA 4 `gfx1201` (Loom HW-RT, HSA)** | **0.282 ms** (`3,552 FPS`) | **0.465 ms** (`2,152 FPS`) | Bit-exact (`MAE 0.0000`) vs `gfx1151` |
| **AMD Strix Halo `gfx1151` (Loom HW-RT, HSA)** | **0.475 ms** (`2,106 FPS`) | **0.747 ms** (`1,339 FPS`) | Bit-exact (`MAE 0.0000`) vs `gfx1201` |
| *Apple M5 Max — Full-Parity Native Metal RT* | *0.497 ms (`2,013 FPS`)* | *0.560 ms (`1,785 FPS`)* | *Reference in-app `Metal RT` fallback* |
