#include <VWPhysics/Walking/Slide.hpp>

#include <cmath>

namespace vw::physics {

Real3 Slide::along(const Real3& wanted, std::span<Barrier> barriers) {
    constexpr int kMostRounds = 40;
    constexpr float kEnough = 1.0e-5F;
    auto step = wanted;
    for (auto& barrier : barriers) {
        barrier.push = 0.0F;
    }
    for (int round = 0; round < kMostRounds; ++round) {
        float changed = 0.0F;
        for (auto& barrier : barriers) {
            // What one has pushed too far it takes back when another has helped.
            const auto missing = -(barrier.normal.dot(step) + barrier.room);
            auto push = barrier.push + missing;
            push = push > 0.0F ? push : 0.0F;
            push = push < barrier.most_push ? push : barrier.most_push;
            const auto more = push - barrier.push;
            barrier.push = push;
            step += barrier.normal * more;
            changed += std::fabs(more);
        }
        if (changed < kEnough) {
            return step;
        }
    }
    constexpr float kSlack = 0.001F;
    for (const auto& barrier : barriers) {
        if (barrier.push < barrier.most_push && barrier.normal.dot(step) + barrier.room < -kSlack) {
            return {};
        }
    }
    return step;
}

}  // namespace vw::physics
