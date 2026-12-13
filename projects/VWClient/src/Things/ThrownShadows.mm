#include <VWClient/Things/ThrownShadows.hpp>

#include <algorithm>
#include <array>
#include <bit>

namespace vw::client {
namespace {

/// Half the sides of the rectangle on the ground that holds the shadow, as x and z.
simd_float2x2 sides_of(const VWThing& thing, simd_float3 normal, simd_float3 sun) {
    constexpr float kSoftEdge = 0.05F;
    const simd_quatf turn{.vector = thing.turn};
    std::array<simd_float2, 3> thrown{};
    for (std::size_t side = 0; side < thrown.size(); ++side) {
        simd_float3 way{};
        way[side] = thing.size[side] / 2;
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

std::size_t ThrownShadows::PlaceHash::operator()(const simd_float3& place) const {
    std::uint64_t mixed = 0;
    for (const auto side : {place.x, place.y, place.z}) {
        mixed = (mixed ^ std::bit_cast<std::uint32_t>(side)) * 0x9E37'79B9'7F4A'7C15U;
        mixed ^= mixed >> 32U;
    }
    return mixed;
}

void ThrownShadows::follow(const WorldGround& ground, simd_float3 sun) {
    // One that is carried around leaves one behind in every frame.
    constexpr std::size_t kMost = 20'000;
    const auto* drawn = ground.server_land();
    const std::pair land{drawn != nullptr ? drawn->ground.land().visit : 0, drawn};
    if (land != land_ || !simd_equal(sun, sun_) || shadows_.size() > kMost) {
        shadows_.clear();
        land_ = land;
        sun_ = sun;
    }
}

const VWThingShadow* ThrownShadows::find(const VWThing& thing, things::Shape shape,
                                         const WorldGround& ground) {
    const auto [found, is_new] = shadows_.try_emplace(thing.place);
    auto& shadow = found->second;
    const auto number = static_cast<unsigned int>(shape);
    if (!is_new && shadow.shape == number && simd_equal(shadow.thing.size, thing.size) &&
        simd_equal(shadow.thing.turn, thing.turn)) {
        return &shadow;
    }
    shadow = {.thing = thing, .shape = number};
    if (work_out(shadow, ground)) {
        return &shadow;
    }
    shadows_.erase(found);
    return nullptr;
}

bool ThrownShadows::work_out(VWThingShadow& shadow, const WorldGround& ground) const {
    const auto& place = shadow.thing.place;
    const auto below = ground.at(place.x, place.z);
    // The higher it is, the further away the sun throws its shadow.
    const auto thrown = std::max(place.y - below.height, 0.0F) / sun_.y;
    const auto x = place.x - sun_.x * thrown;
    const auto z = place.z - sun_.z * thrown;
    const auto there = ground.at(x, z);
    if (!below.is_known || !there.is_known) {
        return false;
    }
    shadow.ground = {x, there.height, z};
    shadow.ground_normal = simd_normalize(simd_float3{-there.rise_x, 1.0F, -there.rise_z});
    const auto sides = sides_of(shadow.thing, shadow.ground_normal, sun_);
    shadow.along = sides.columns[0];
    shadow.across = sides.columns[1];
    return true;
}

}  // namespace vw::client
