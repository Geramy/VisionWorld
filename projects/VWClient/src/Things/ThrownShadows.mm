#include <VWClient/Things/ThrownShadows.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>

namespace vw::client {
namespace {

/// How far the sun turns, as a share of a whole radian, before shadows are worked out anew:
/// a quarter of a degree. The pixels ask the sun as it is now, so until then nothing is wrong.
constexpr float kSunTurns = 0.0044F;

/// Half the sides of the rectangle on the ground that holds the shadow, as x and z.
/// `edge` metres are left free on each side.
simd_float2x2 sides_of(const VWThing& thing, simd_float3 normal, simd_float3 sun, float edge) {
    const auto turn = simd_quaternion(thing.turn);
    const simd_float3 size{thing.size.x, thing.size.y, thing.size.z};
    std::array<simd_float2, 3> thrown{};
    for (std::size_t side = 0; side < thrown.size(); ++side) {
        simd_float3 way{};
        way[side] = size[side] / 2;
        way = simd_act(turn, way);
        const auto on_ground = way - sun * (simd_dot(way, normal) / std::max(simd_dot(sun, normal), 0.05F));
        thrown[side] = on_ground.xz;
    }
    const auto longest = *std::ranges::max_element(thrown, {}, [](simd_float2 way) { return simd_length(way); });
    const auto along = simd_normalize(longest);
    const simd_float2 across{-along.y, along.x};
    simd_float2 half = simd_float2(edge);
    for (const auto& way : thrown) {
        half += simd_abs(simd_float2{simd_dot(way, along), simd_dot(way, across)});
    }
    return {along * half.x, across * half.y};
}

}  // namespace

void ThrownShadows::follow(const WorldGround& ground, simd_float3 sun, std::size_t blocks) {
    const auto* drawn = ground.server_land();
    const std::pair land{drawn != nullptr ? drawn->land.visit : 0, drawn};
    if (land != land_ || simd_distance(sun, sun_) > kSunTurns) {
        land_ = land;
        sun_ = sun;
        ++light_;
    }
    changed_ = 0;
    renewed_ = 0;
    worked_out_ = 0;
    if (kept_.size() < blocks) {
        kept_.resize(blocks);
    }
}

ThrownShadows::Shadows ThrownShadows::of(std::size_t number, const ThingBlock& block, const ThingScene& things,
                                         const WorldGround& ground) {
    // A shadow that is a little old looks right, and looking up the ground takes time.
    constexpr std::size_t kMostRenewed = 200;
    constexpr std::size_t kMostChanged = 256;
    auto& kept = kept_[number];
    const bool is_other = kept.filled != block.filled();
    if (is_other && changed_ >= kMostChanged) {
        // Until it is its turn: those from before the change, but none from another place.
        if (kept.owner != block.owner() || kept.stood != block.stood()) {
            return {{}, 0.0F};
        }
    } else if (is_other || (kept.light != light_ && renewed_ < kMostRenewed)) {
        (is_other ? changed_ : renewed_) += block.count();
        ++worked_out_;
        work_out(kept, block, things, ground);
    } else if (kept.stood != block.stood()) {
        move(kept, block);
    }
    return {std::span{kept.shadows}.first(kept.count), kept.beyond};
}

void ThrownShadows::prepare(std::size_t number, const ThingBlock& block, const ThingScene& things,
                            const WorldGround& ground) {
    if (changed_ == 0 && kept_[number].filled != block.filled()) {
        (void)of(number, block, things, ground);
    }
}

void ThrownShadows::work_out(Kept& kept, const ThingBlock& block, const ThingScene& things,
                             const WorldGround& ground) const {
    constexpr float kMostReach = 12.0F;
    kept.count = 0;
    kept.beyond = 0.0F;
    kept.filled = block.filled();
    kept.owner = block.owner();
    kept.stood = block.stood();
    kept.light = light_;
    for (std::size_t place = 0; place < block.count(); ++place) {
        const auto& thing = block.instance(place);
        const auto reach = std::hypot(thing.size.x, thing.size.y, thing.size.z) / 2;
        if (block.is_hidden(place) || reach > kMostReach) {
            continue;
        }
        auto& shadow = kept.shadows[kept.count];
        shadow.thing = std::bit_cast<VWThing>(thing);
        if (!throw_one(shadow, ground)) {
            continue;
        }
        // The outline of what was imported is not known here, and a round one is wrong least.
        const auto* facts = things.shape_of(block.model(place));
        shadow.shape = static_cast<unsigned int>(facts != nullptr ? facts->shape : things::Shape::Ball);
        const auto from_thing = simd_length(shadow.ground - simd_float3{thing.place.x, thing.place.y, thing.place.z});
        const auto wide = reach / sun_.y;
        kept.beyond = std::max(kept.beyond, from_thing + std::hypot(wide, reach, wide));
        kept.places[kept.count++] = static_cast<std::uint8_t>(place);
    }
}

void ThrownShadows::move(Kept& kept, const ThingBlock& block) {
    kept.stood = block.stood();
    for (std::size_t i = 0; i < kept.count; ++i) {
        auto& shadow = kept.shadows[i];
        const auto now = std::bit_cast<VWThing>(block.instance(kept.places[i]));
        const auto& before = shadow.thing.place;
        shadow.ground += simd_float3{now.place.x - before.x, now.place.y - before.y, now.place.z - before.z};
        shadow.thing = now;
    }
}

bool ThrownShadows::throw_one(VWThingShadow& shadow, const WorldGround& ground) const {
    const auto& place = shadow.thing.place;
    const auto below = ground.height_at(place.x, place.z);
    if (!below) {
        return false;
    }
    // The higher it is, the further away the sun throws its shadow.
    const auto thrown = std::max(place.y - *below, 0.0F) / sun_.y;
    const auto x = place.x - sun_.x * thrown;
    const auto z = place.z - sun_.z * thrown;
    const auto there = ground.at(x, z);
    if (!there.is_known) {
        return false;
    }
    shadow.ground = {x, there.height, z};
    shadow.ground_normal = simd_normalize(simd_float3{-there.rise_x, 1.0F, -there.rise_z});
    constexpr float kSoftEdge = 0.05F;
    const auto sides = sides_of(shadow.thing, shadow.ground_normal, sun_, kSoftEdge + kSunTurns * thrown / sun_.y);
    shadow.along = sides.columns[0];
    shadow.across = sides.columns[1];
    return true;
}

}  // namespace vw::client
