#include <VWFrameTimes/Check/ShadowCheck.hpp>

#include <VWClient/Performance/RouteLand.hpp>
#include <VWClient/Performance/RouteTown.hpp>
#include <VWClient/Things/ThrownShadows.hpp>
#include <VWClientCore/Scene/SceneList.hpp>
#include <VWClientCore/Things/ThingScene.hpp>
#include <VWClientCore/World/SceneMove.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <numbers>
#include <vector>

namespace vw::frame_times {
namespace {

using client::Scene;
using client::SceneView;
using client::ThingsMoment;
using client::WorldGround;

constexpr float kNearMetres = 90.0F;

/// Turns from east to west, so many degrees after the one that the route has.
simd_float3 sun_after(float degrees) {
    const auto turn = simd_quaternion(degrees * std::numbers::pi_v<float> / 180.0F, simd_float3{0, 0, 1});
    return simd_act(turn, simd_normalize(simd_float3{0.45F, 0.55F, -0.35F}));
}

/// The way from the picture of one moment to the shadows near the middle of it.
class Maker {
public:
    std::vector<VWThingShadow> shadows(const ThingsMoment& town, const Scene& scene, const WorldGround& ground,
                                       const avatar::Vector3& viewer, float sun_degrees = 0.0F) {
        // What can be seen does not matter, only what is near.
        const std::array<SceneView::Matrix, 1> eyes{{{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, -1, 0, 0, 0.1F, 0}}};
        things_.follow(town, scene);
        list_.look({viewer, eyes, 1.0F});
        thrown_.follow(ground, sun_after(sun_degrees), list_.block_count());
        std::vector<VWThingShadow> all;
        list_.each_block_near(kNearMetres, [&](std::size_t number, const auto& block, const auto&) {
            const auto some = thrown_.of(number, block, things_, ground).shadows;
            all.insert(all.end(), some.begin(), some.end());
        });
        return all;
    }
    /// The same some pictures later, when all that came at once has had its turn.
    std::vector<VWThingShadow> settled(const ThingsMoment& town, const Scene& scene, const WorldGround& ground,
                                       const avatar::Vector3& viewer, float sun_degrees = 0.0F) {
        constexpr int kPictures = 60;
        for (int i = 0; i < kPictures; ++i) {
            (void)shadows(town, scene, ground, viewer, sun_degrees);
            most_ = std::max(most_, thrown_.worked_out());
        }
        return shadows(town, scene, ground, viewer, sun_degrees);
    }
    /// How many blocks were worked out in one picture of settled(), at most.
    [[nodiscard]] std::size_t most() const { return most_; }
    [[nodiscard]] std::size_t worked_out() const { return thrown_.worked_out(); }

private:
    client::SceneList list_;
    client::ThingScene things_{list_};
    client::ThrownShadows thrown_;
    std::size_t most_ = 0;
};

/// The largest way between two that should be the same. Endless when they are not as many.
float apart(const std::vector<VWThingShadow>& kept, const std::vector<VWThingShadow>& fresh) {
    if (kept.size() != fresh.size() || kept.empty()) {
        return INFINITY;
    }
    constexpr float kOther = 0.01F;
    // Of a cube or a ball two sides may be the longest, and either gives a rectangle that fits.
    const auto most_others = kept.size() / 200;
    std::size_t others = 0;
    float furthest = 0.0F;
    for (std::size_t i = 0; i < kept.size(); ++i) {
        const auto& a = kept[i];
        const auto& b = fresh[i];
        const simd_float3 thing{a.thing.place.x - b.thing.place.x, a.thing.place.y - b.thing.place.y,
                                a.thing.place.z - b.thing.place.z};
        furthest = std::max({furthest, simd_distance(a.ground, b.ground), simd_length(thing),
                             a.shape == b.shape ? 0.0F : INFINITY});
        others += simd_distance(a.along, b.along) + simd_distance(a.across, b.across) > kOther ? 1 : 0;
    }
    return others > most_others ? INFINITY : furthest;
}

}  // namespace

bool ShadowCheck::run() const {
    auto ground = client::RouteLand::make(device_);
    const auto scene = client::RouteLand::scene();
    const auto town = client::RouteTown::around(
        scene, [&](float x, float z) { return ground.at(x, z).height; }, 0.0F, 0.0F, 128.0F);
    const avatar::Vector3 viewer{0.0F, 2.0F + client::RouteLand::kLiftMetres, 0.0F};

    Maker keeper;
    const auto before = keeper.settled(town, scene, ground, viewer);
    const auto again = apart(keeper.shadows(town, scene, ground, viewer), before);

    // As far as the scene moves with a player who walks.
    const auto moved = scene.moved_to(scene.at({400.0F, 0.0F, -300.0F}));
    const auto move = client::SceneMove::between(scene, moved);
    ground.carry(move);
    const auto there = move(viewer);
    // Finds the ground with a hair's breadth of difference, as places in the scene are rounded.
    constexpr float kMost = 0.002F;
    const auto after_move = apart(keeper.shadows(town, moved, ground, there),
                                  Maker{}.settled(town, moved, ground, there));

    // One thing is gone, and in the same picture its shadow.
    auto one_less = town;
    one_less.hidden.push_back(std::next(town.squares.begin(), static_cast<std::ptrdiff_t>(town.squares.size() / 2))->second->front().id);
    const auto after_one = apart(keeper.shadows(one_less, moved, ground, there),
                                 Maker{}.settled(one_less, moved, ground, there));

    auto changed = town;
    changed.hidden.push_back(town.squares.begin()->second->front().id);
    for (const auto& [square, things] : town.squares) {
        changed.hidden.push_back(things->back().id);
    }
    std::ranges::sort(changed.hidden);
    const auto fewer = keeper.settled(changed, moved, ground, there);
    const auto after_hiding = apart(fewer, Maker{}.settled(changed, moved, ground, there));

    // A day takes many minutes at least, so in a picture the sun hardly moves.
    constexpr float kCreeps = 0.002F;
    std::size_t worked_out = 0;
    float sun = 0.0F;
    for (int i = 0; i < 100; ++i) {
        (void)keeper.shadows(changed, moved, ground, there, sun += kCreeps);
        worked_out += keeper.worked_out();
    }
    // Later that day, and after some pictures, as not all are worked out in the same one.
    for (int i = 0; i < 40; ++i) {
        (void)keeper.shadows(changed, moved, ground, there, 5.0F);
    }
    const auto after_hours = apart(keeper.shadows(changed, moved, ground, there, 5.0F),
                                   Maker{}.settled(changed, moved, ground, there, 5.0F));

    std::printf("%zu blocks worked out while the sun crept, shadows %.4f m away hours later\n", worked_out, after_hours);
    std::printf("%zu shadows. Kept ones are %.4f m from fresh ones, %.4f after the scene moved, %.4f after some "
                "were hidden\n", before.size(), again, after_move, after_hiding);
    // 64 things each, with those that are only a little old.
    constexpr std::size_t kMostBlocks = 12;
    std::printf("%.4f after one was hidden, %zu blocks in one picture at most\n", after_one, keeper.most());
    return after_one < kMost && keeper.most() <= kMostBlocks && again == 0.0F && after_move < kMost && after_hiding < kMost && worked_out == 0 &&
           after_hours < kMost;
}

}  // namespace vw::frame_times
