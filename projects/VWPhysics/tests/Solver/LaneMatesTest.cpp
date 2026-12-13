#include <VWPhysics/Solver/SolverJob.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <random>
#include <span>
#include <vector>

namespace vw::physics::test {
namespace {

/// Many touches between two things each that have nothing to do with each other.
struct Strangers {
    std::vector<BodyMotion> motions{{}};
    std::vector<BodyMass> masses{{}};
    std::vector<Manifold> manifolds;
    std::vector<Manifold> none;
    std::vector<Touch> touches;
    std::vector<std::uint32_t> members;
    std::vector<Group> groups;

    explicit Strangers(std::uint32_t count) {
        std::mt19937 random{11};
        const auto between = [&random](float low, float high) {
            return low + (high - low) * static_cast<float>(random() % 4096) / 4096.0F;
        };
        for (std::uint32_t i = 0; i < count; ++i) {
            for (int k = 0; k < 2; ++k) {
                BodyMass mass;
                mass.ease = {between(1.0F, 4.0F), between(1.0F, 4.0F), between(1.0F, 4.0F),
                             between(-0.3F, 0.3F), between(-0.3F, 0.3F), between(-0.3F, 0.3F)};
                mass.lightness = between(0.1F, 2.0F);
                mass.is_free = 1.0F;
                BodyMotion motion;
                // A third of them stand still, with zeros of both signs.
                motion.speed = i % 3 == 0 ? Real3{-0.0F, 0.0F, -0.0F}
                                          : Real3{between(-2.0F, 2.0F), -0.0F, between(-2.0F, 2.0F)};
                motion.spin = i % 3 == 1 ? Real3{between(-2.0F, 2.0F), -0.0F, 0.0F}
                                         : Real3{-0.0F, -0.0F, -0.0F};
                masses.push_back(mass);
                motions.push_back(motion);
                members.push_back(2 * i + static_cast<std::uint32_t>(k) + 1);
            }
            Manifold manifold;
            const int axis = static_cast<int>(random() % 3);
            manifold.normal = {axis == 0 ? 1.0F : 0.0F, axis == 1 ? -1.0F : 0.0F,
                               axis == 2 ? 1.0F : -0.0F};
            manifold.offset = manifold.normal;
            manifold.friction = i % 4 == 0 ? 0.0F : 0.6F;
            manifold.bounce = i % 5 == 0 ? 0.5F : 0.0F;
            manifold.rolling = i % 7 == 0 ? 0.01F : 0.0F;
            manifold.count = 1 + random() % Manifold::kMostPoints;
            for (std::uint32_t p = 0; p < manifold.count; ++p) {
                manifold.points[p].arm = {between(-0.5F, 0.5F), between(-0.5F, 0.5F),
                                          between(-0.5F, 0.5F)};
                manifold.points[p].gap = between(-0.01F, 0.01F);
                manifold.points[p].mark = p;
            }
            manifolds.push_back(manifold);
            touches.push_back({2 * i + 1, 2 * i + 2, i, true, true, false, false});
            groups.push_back({i, i + 1, 2 * i, 2 * i + 2});
        }
    }

    void solve(std::size_t first, std::size_t last) {
        const SolverJob job{motions, masses,  manifolds, none, touches,
                            members, groups, 1.0F / 60.0F, 4,  1.0F};
        job.work({first, last});
    }
};

template <typename T>
[[nodiscard]] bool same_bytes(const std::vector<T>& a, const std::vector<T>& b) {
    return a.size() == b.size() && std::memcmp(a.data(), b.data(), a.size() * sizeof(T)) == 0;
}

TEST(LaneMatesTest, WhoIsSolvedBesideATouchChangesNoBit) {
    constexpr std::uint32_t kCount = 500;
    Strangers together{kCount};
    Strangers alone{kCount};
    together.solve(0, kCount);
    for (std::size_t i = 0; i < kCount; ++i) {
        alone.solve(i, i + 1);
    }
    EXPECT_TRUE(same_bytes(together.motions, alone.motions));
    EXPECT_TRUE(same_bytes(together.manifolds, alone.manifolds));
}

}  // namespace
}  // namespace vw::physics::test
