#include <VWBot/Crowd/ElbowRoom.hpp>

#include <VWBot/Crowd/Gait.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <numbers>
#include <span>

namespace vw::bot {
namespace {

constexpr float kLookSeconds = 2.6F;
constexpr float kLookStep = 0.25F;
/// Those behind them hardly matter.
constexpr std::size_t kMostToMind = 8;

// The ways and paces to choose from, compared with the wanted ones.
constexpr int kTurnsEachWay = 9;
constexpr float kTurn = std::numbers::pi_v<float> / 12.0F;
constexpr std::array kPaces{1.0F, 0.6F, 0.25F};

// What speaks against a velocity, found by trying it with crowds of 20 to 150.
constexpr float kMeetingWeight = 12.0F;
constexpr float kChangeWeight = 0.3F;
constexpr float kOtherSideWeight = 0.6F;

float distance_squared(const wire::Vec3& place) {
    return place.x() * place.x() + place.z() * place.z();
}

float apart(const wire::Vec3& a, const wire::Vec3& b) {
    return std::hypot(a.x() - b.x(), a.z() - b.z());
}

/// How soon and how closely a bot that goes over from `now` to `goal` meets somebody, 0 for
/// nobody. Coming nearer to someone who is too near already counts, leaving them does not.
float meeting(const wire::Vec3& now, const wire::Vec3& goal,
              std::span<const ElbowRoom::Other> others) {
    const auto change_seconds =
        std::max(apart(now, goal) / Gait::kMetresPerSecondSquared, kLookStep);
    float x = 0.0F;
    float z = 0.0F;
    for (auto seconds = kLookStep; seconds < kLookSeconds; seconds += kLookStep) {
        const auto share = std::min(seconds / change_seconds, 1.0F);
        x += kLookStep * std::lerp(now.x(), goal.x(), share);
        z += kLookStep * std::lerp(now.z(), goal.z(), share);
        for (const auto& [place, velocity] : others) {
            const auto away = std::hypot(place.x() + velocity.x() * seconds - x,
                                         place.z() + velocity.z() * seconds - z);
            if (away < ElbowRoom::kMetres && away * away < distance_squared(place)) {
                return (1.0F / seconds - 1.0F / kLookSeconds) * (2.0F - away / ElbowRoom::kMetres);
            }
        }
    }
    return 0.0F;
}

}  // namespace

wire::Vec3 ElbowRoom::around(const wire::Vec3& wanted, const wire::Vec3& now,
                             std::span<Other> everyone) {
    const auto others = everyone.first(std::min(everyone.size(), kMostToMind));
    std::ranges::partial_sort(everyone, everyone.begin() + std::ssize(others), {},
                              [](const Other& other) { return distance_squared(other.place); });
    const auto speed = std::hypot(wanted.x(), wanted.z());
    if (speed <= 0.0F || meeting(now, wanted, others) <= 0.0F) {
        side_ = 0;
        return wanted;
    }
    const auto against = [&](const wire::Vec3& velocity) {
        return apart(velocity, wanted) + kChangeWeight * apart(velocity, now) +
               kMeetingWeight * meeting(now, velocity, others);
    };
    const auto heading = std::atan2(wanted.z(), wanted.x());
    wire::Vec3 best{0.0F, wanted.y(), 0.0F};
    auto best_side = side_;
    auto least = against(best);
    for (int turns = -kTurnsEachWay; turns <= kTurnsEachWay; ++turns) {
        const auto side = turns == 0 ? side_ : std::clamp(turns, -1, 1);
        const auto way = heading + kTurn * static_cast<float>(turns);
        for (const auto pace : kPaces) {
            const wire::Vec3 velocity{speed * pace * std::cos(way), wanted.y(),
                                      speed * pace * std::sin(way)};
            const auto cost = against(velocity) + (side * side_ < 0 ? kOtherSideWeight : 0.0F);
            if (cost < least) {
                least = cost;
                best = velocity;
                best_side = side;
            }
        }
    }
    side_ = best_side;
    return best;
}

}  // namespace vw::bot
