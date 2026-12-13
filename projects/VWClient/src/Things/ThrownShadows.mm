#include <VWClient/Things/ThrownShadows.hpp>

#include <VWClientCore/Scene/ThingBlock.hpp>

#include <algorithm>
#include <array>
#include <limits>

namespace vw::client {
namespace {

/// Half the sides of the rectangle on the ground that holds the shadow, as x and z.
simd_float2x2 sides_of(const SceneInstance& thing, simd_float3 normal, simd_float3 sun) {
    constexpr float kSoftEdge = 0.05F;
    const auto turn = simd_quaternion(thing.turn.x, thing.turn.y, thing.turn.z, thing.turn.w);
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
    simd_float2 half = simd_float2(kSoftEdge);
    for (const auto& way : thrown) {
        half += simd_abs(simd_float2{simd_dot(way, along), simd_dot(way, across)});
    }
    return {along * half.x, across * half.y};
}

}  // namespace

void ThrownShadows::follow(const WorldGround& ground, simd_float3 sun, std::size_t slots) {
    const auto* drawn = ground.server_land();
    const std::pair land{drawn != nullptr ? drawn->land.visit : 0, drawn};
    if (land != land_ || !simd_equal(sun, sun_)) {
        land_ = land;
        sun_ = sun;
        ++light_;
    }
    renewed_ = 0;
    ++frame_;
    if (kept_.size() < slots) {
        kept_.resize(slots);
        blocks_.resize(slots / ThingBlock::kThings);
    }
}

float ThrownShadows::beyond(std::size_t block, std::uint32_t filled) {
    constexpr std::size_t kFrames = 16;
    auto& known = blocks_[block];
    if (known.filled != filled || known.light != light_) {
        known = {.filled = filled, .light = light_};
        return std::numeric_limits<float>::infinity();
    }
    return (block + frame_) % kFrames == 0 ? std::numeric_limits<float>::infinity() : known.furthest;
}

void ThrownShadows::note(const NearThing& thing, float metres) {
    auto& furthest = blocks_[thing.slot / ThingBlock::kThings].furthest;
    furthest = std::max(furthest, metres);
}

const ThrownShadows::Thrown* ThrownShadows::find(const NearThing& thing, const WorldGround& ground) {
    // A shadow that is a little old looks right, and looking up the ground takes time.
    constexpr std::size_t kMostRenewed = 200;
    auto& kept = kept_[thing.slot];
    const bool is_other = kept.filled != thing.filled;
    if (is_other || (kept.light != light_ && renewed_ < kMostRenewed)) {
        renewed_ += is_other ? 0 : 1;
        kept = work_out(thing, ground);
    }
    return kept.is_known ? &kept.thrown : nullptr;
}

ThrownShadows::Kept ThrownShadows::work_out(const NearThing& thing, const WorldGround& ground) const {
    Kept kept{.thrown = {}, .filled = thing.filled, .light = light_};
    const auto& place = thing.instance.place;
    const auto below = ground.at(place.x, place.z);
    // The higher it is, the further away the sun throws its shadow.
    const auto thrown = std::max(place.y - below.height, 0.0F) / sun_.y;
    const auto x = place.x - sun_.x * thrown;
    const auto z = place.z - sun_.z * thrown;
    const auto there = ground.at(x, z);
    kept.is_known = below.is_known && there.is_known;
    if (kept.is_known) {
        const auto normal = simd_normalize(simd_float3{-there.rise_x, 1.0F, -there.rise_z});
        const auto sides = sides_of(thing.instance, normal, sun_);
        kept.thrown = {.from_thing = simd_float3{x - place.x, there.height - place.y, z - place.z},
                       .ground_normal = normal,
                       .along = sides.columns[0],
                       .across = sides.columns[1]};
    }
    return kept;
}

}  // namespace vw::client
