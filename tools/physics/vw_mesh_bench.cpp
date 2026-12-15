#include <VWPhysics/Backends/Loom/AmdChip.hpp>
#include <VWPhysics/Backends/Loom/ChipMeshContacts.hpp>
#include <VWPhysics/Backends/Loom/MetalChip.hpp>
#include <VWPhysics/Contacts/MeshTouch.hpp>
#include <VWPhysics/Queries/ShapeRay.hpp>
#include <VWPhysics/Registry/Catalogue.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <vector>

using namespace vw::physics;

namespace {

/// Builds a ~4,800-triangle hollow rotorcraft-like mesh (open cabin + walls + tail + rotors).
void make_rotorcraft_mesh(std::vector<Real3>& pts, std::vector<std::uint32_t>& idx) {
    auto add_grid_wall = [&](Real3 origin, Real3 u, Real3 v, int nu, int nv) {
        const auto base = static_cast<std::uint32_t>(pts.size());
        for (int j = 0; j <= nv; ++j) {
            for (int i = 0; i <= nu; ++i) {
                const float fu = static_cast<float>(i) / static_cast<float>(nu);
                const float fv = static_cast<float>(j) / static_cast<float>(nv);
                pts.push_back(origin + u * fu + v * fv);
            }
        }
        const int stride = nu + 1;
        for (int j = 0; j < nv; ++j) {
            for (int i = 0; i < nu; ++i) {
                const auto a = base + static_cast<std::uint32_t>(j * stride + i);
                const auto b = a + 1;
                const auto c = a + static_cast<std::uint32_t>(stride);
                const auto d = c + 1;
                idx.insert(idx.end(), {a, b, d, a, d, c});
            }
        }
    };
    // Cabin floor, roof, back, left, tail boom, main rotor disc (4800 tris total, +X open door).
    add_grid_wall({-3.0F, 0.0F, -1.4F}, {6.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 2.8F}, 20, 20);  // 800
    add_grid_wall({-3.0F, 2.4F, -1.4F}, {6.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 2.8F}, 20, 20);  // 800
    add_grid_wall({-3.0F, 0.0F, -1.4F}, {0.0F, 2.4F, 0.0F}, {0.0F, 0.0F, 2.8F}, 20, 20);  // 800
    add_grid_wall({-3.0F, 0.0F, -1.4F}, {6.0F, 0.0F, 0.0F}, {0.0F, 2.4F, 0.0F}, 20, 20);  // 800
    add_grid_wall({-9.0F, 1.4F, -0.4F}, {6.0F, 0.0F, 0.0F}, {0.0F, 0.8F, 0.8F}, 20, 20);  // 800
    add_grid_wall({-5.0F, 3.4F, -5.0F}, {10.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 10.0F}, 20, 20); // 800
}

template <typename Chip>
void bench_chip(const char* name, Chip& chip, const Catalogue& cat,
                const std::vector<MeshPairWork>& pairs, const std::vector<Manifold>& cpu_m,
                const std::vector<MeshRayWork>& rays, const std::vector<MeshRayOut>& cpu_r) {
    if (!chip.is_ready()) {
        std::cout << name << ": not available on this machine\n";
        return;
    }
    ChipMeshContacts gpu;
    if (!gpu.load(chip)) {
        std::cout << name << ": failed to load MeshContacts/MeshRays kernels\n";
        return;
    }
    std::vector<Manifold> gm(pairs.size());
    std::vector<MeshRayOut> gr(rays.size());
    // Warm up + upload geometry once.
    if (!gpu.run_contacts(chip, cat.meshes(), cat.hulls(), pairs, gm) ||
        !gpu.run_rays(chip, cat.meshes(), rays, gr)) {
        std::cout << name << ": GPU dispatch failed\n";
        return;
    }
    // Verify accuracy against CPU.
    int m_mismatch = 0;
    float max_gap_err = 0.0F;
    for (std::size_t i = 0; i < pairs.size(); ++i) {
        if (gm[i].count != cpu_m[i].count) {
            ++m_mismatch;
        } else if (gm[i].count > 0) {
            max_gap_err = std::max(max_gap_err, std::fabs(gm[i].points[0].gap - cpu_m[i].points[0].gap));
        }
    }
    int r_mismatch = 0;
    float max_t_err = 0.0F;
    for (std::size_t i = 0; i < rays.size(); ++i) {
        if (gr[i].hit != cpu_r[i].hit) {
            ++r_mismatch;
        } else if (gr[i].hit) {
            max_t_err = std::max(max_t_err, std::fabs(gr[i].part - cpu_r[i].part));
        }
    }
    constexpr int kRuns = 20;
    double c_wall = 0.0, c_chip = 0.0, r_wall = 0.0, r_chip = 0.0;
    for (int r = 0; r < kRuns; ++r) {
        const auto t0 = std::chrono::steady_clock::now();
        static_cast<void>(gpu.run_contacts(chip, cat.meshes(), cat.hulls(), pairs, gm));
        c_wall += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        c_chip += chip.milliseconds();
        const auto t1 = std::chrono::steady_clock::now();
        static_cast<void>(gpu.run_rays(chip, cat.meshes(), rays, gr));
        r_wall += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count();
        r_chip += chip.milliseconds();
    }
    std::cout << name << ":\n"
              << "  Contacts (" << pairs.size() << " pairs): wall " << (c_wall / kRuns)
              << " ms, GPU " << (c_chip / kRuns) << " ms  (mismatch=" << m_mismatch
              << ", max_gap_err=" << max_gap_err << ")\n"
              << "  Rays     (" << rays.size() << " rays):  wall " << (r_wall / kRuns)
              << " ms, GPU " << (r_chip / kRuns) << " ms  (mismatch=" << r_mismatch
              << ", max_t_err=" << max_t_err << ")\n";
}

}  // namespace

int main(int argc, char** argv) {
    const std::string kernel_dir = argc > 1 ? argv[1] : "build/kernels";
    const std::size_t n_pairs = argc > 2 ? static_cast<std::size_t>(std::stoul(argv[2])) : 8192;
    const std::size_t n_rays = argc > 3 ? static_cast<std::size_t>(std::stoul(argv[3])) : 32768;

    std::vector<Real3> pts;
    std::vector<std::uint32_t> idx;
    make_rotorcraft_mesh(pts, idx);

    Catalogue cat;
    constexpr ShapeId kHeli{1};
    const auto t_bvh0 = std::chrono::steady_clock::now();
    if (cat.add_mesh(kHeli, pts, idx) != Refusal::None) {
        std::cerr << "Failed to build mesh BVH\n";
        return 1;
    }
    const double bvh_ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t_bvh0).count();
    const auto* header = cat.find_mesh(kHeli);
    const auto* shape = cat.find(kHeli);
    std::cout << "Mesh BVH: " << header->tri_count << " tris, " << header->node_count
              << " nodes (" << (header->node_count * sizeof(MeshNode) + header->tri_count * sizeof(MeshTriangle)) / 1024
              << " KiB), built in " << bvh_ms << " ms\n";

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> dx(-6.0F, 6.0F), dy(-2.0F, 4.0F), dz(-5.0F, 5.0F);
    std::vector<MeshPairWork> pairs(n_pairs);
    for (std::size_t i = 0; i < n_pairs; ++i) {
        pairs[i].mesh_shape = *shape;
        pairs[i].mesh_turn = {};
        pairs[i].other_shape = (i % 3 == 0) ? Shape::capsule(0.5F, 0.3F)
                               : (i % 3 == 1) ? Shape::ball(0.25F)
                                              : Shape::box({0.3F, 0.3F, 0.3F});
        pairs[i].other_turn = {};
        pairs[i].offset = {dx(rng), dy(rng), dz(rng)};
        pairs[i].margin = 0.02F;
        pairs[i].flipped = 0;
    }
    std::vector<MeshRayWork> rays(n_rays);
    for (std::size_t i = 0; i < n_rays; ++i) {
        rays[i].mesh_shape = *shape;
        rays[i].mesh_turn = {};
        rays[i].from = {dx(rng), dy(rng) + 3.0F, dz(rng)};
        rays[i].way = {-rays[i].from.x * 1.5F, -8.0F, -rays[i].from.z * 1.5F};
    }

    // CPU single-thread baseline + reference output.
    std::vector<Manifold> cpu_m(n_pairs);
    std::vector<MeshRayOut> cpu_r(n_rays);
    std::size_t contact_hits = 0, ray_hits = 0;
    const auto tc0 = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < n_pairs; ++i) {
        cpu_m[i].offset = pairs[i].offset;
        if (MeshTouch::find(pairs[i].mesh_shape, pairs[i].mesh_turn, pairs[i].other_shape,
                            pairs[i].other_turn, cat.hulls(), cat.meshes(), pairs[i].margin,
                            cpu_m[i])) {
            ++contact_hits;
        }
    }
    const double cpu_c_ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tc0).count();
    const auto tr0 = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < n_rays; ++i) {
        if (const auto h = ShapeRay::cast(rays[i].mesh_shape, cat.hulls(), rays[i].mesh_turn,
                                          {rays[i].from, rays[i].way}, cat.meshes())) {
            cpu_r[i] = {h->part, h->normal, 1, {}};
            ++ray_hits;
        }
    }
    const double cpu_r_ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tr0).count();
    std::cout << "CPU 1-thread:\n"
              << "  Contacts (" << n_pairs << " pairs, " << contact_hits << " hits): " << cpu_c_ms << " ms\n"
              << "  Rays     (" << n_rays << " rays,  " << ray_hits << " hits): " << cpu_r_ms << " ms\n";

    // CPU multi-thread baseline.
    const unsigned threads = std::max(1U, std::thread::hardware_concurrency());
    auto run_mt = [&](auto fn, std::size_t total) {
        std::vector<std::thread> pool;
        const auto t0 = std::chrono::steady_clock::now();
        for (unsigned t = 0; t < threads; ++t) {
            const auto first = (total * t) / threads;
            const auto last = (total * (t + 1)) / threads;
            pool.emplace_back([&, first, last] { fn(first, last); });
        }
        for (auto& th : pool) th.join();
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    };
    std::vector<Manifold> mt_m(n_pairs);
    std::vector<MeshRayOut> mt_r(n_rays);
    const double mt_c_ms = run_mt([&](std::size_t a, std::size_t b) {
        for (std::size_t i = a; i < b; ++i) {
            mt_m[i].offset = pairs[i].offset;
            static_cast<void>(MeshTouch::find(pairs[i].mesh_shape, pairs[i].mesh_turn,
                                              pairs[i].other_shape, pairs[i].other_turn,
                                              cat.hulls(), cat.meshes(), pairs[i].margin, mt_m[i]));
        }
    }, n_pairs);
    const double mt_r_ms = run_mt([&](std::size_t a, std::size_t b) {
        for (std::size_t i = a; i < b; ++i) {
            if (const auto h = ShapeRay::cast(rays[i].mesh_shape, cat.hulls(), rays[i].mesh_turn,
                                              {rays[i].from, rays[i].way}, cat.meshes())) {
                mt_r[i] = {h->part, h->normal, 1, {}};
            }
        }
    }, n_rays);
    std::cout << "CPU " << threads << "-thread:\n"
              << "  Contacts: " << mt_c_ms << " ms\n"
              << "  Rays:     " << mt_r_ms << " ms\n";

#ifdef __APPLE__
    MetalChip metal{kernel_dir};
    bench_chip("Apple Silicon Metal GPU", metal, cat, pairs, cpu_m, rays, cpu_r);
#else
    AmdChip<BackEndId::LoomGfx1151> igpu{kernel_dir};
    bench_chip("AMD gfx1151 (Radeon 8060S iGPU)", igpu, cat, pairs, cpu_m, rays, cpu_r);
    AmdChip<BackEndId::LoomGfx1201> dgpu{kernel_dir};
    bench_chip("AMD gfx1201 (Radeon AI PRO R9700 dGPU)", dgpu, cat, pairs, cpu_m, rays, cpu_r);
#endif
    return 0;
}
