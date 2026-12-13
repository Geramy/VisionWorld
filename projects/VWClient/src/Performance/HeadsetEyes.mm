#include <VWClient/Performance/HeadsetEyes.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <numbers>
#include <span>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
/// 32 pixels for a degree in the middle.
constexpr float kPointsForTangent = 32.0F / kDegree;

/// In degrees.
constexpr float kOutwards = 60.0F;
constexpr float kInwards = 45.0F;
constexpr float kUp = 45.0F;
constexpr float kDown = 50.0F;

/// Pixels for a point, so many degrees from the middle. The chip rounds them up, so those at the sides are a
/// little lower than the headset's, and the picture comes out as that one does.
struct Fineness {
    float degrees;
    float pixels;
};
constexpr std::array kAcross{Fineness{-60, 0.10F},  Fineness{-45, 0.10F}, Fineness{-34, 0.21F}, Fineness{-28, 0.26F},
                             Fineness{-20, 0.718F}, Fineness{-4, 1},      Fineness{4, 1},        Fineness{20, 0.69F},
                             Fineness{28, 0.26F},  Fineness{34, 0.21F}, Fineness{45, 0.10F}};
constexpr std::array kDownwards{Fineness{-45, 0.10F}, Fineness{-34, 0.21F}, Fineness{-20, 0.42F}, Fineness{-4, 1},
                                Fineness{0, 1},       Fineness{14, 0.94F},   Fineness{22, 0.887F},  Fineness{26, 0.54F},
                                Fineness{30, 0.26F}, Fineness{36, 0.21F},  Fineness{50, 0.10F}};

float tangent(float degrees) {
    return std::tan(degrees * kDegree);
}

float pixels_at(std::span<const Fineness> places, float at) {
    const auto next =
        std::ranges::find_if(places, [at](const Fineness& place) { return tangent(place.degrees) >= at; });
    if (next == places.begin() || next == places.end()) {
        return next == places.end() ? places.back().pixels : places.front().pixels;
    }
    const auto& before = *std::prev(next);
    const auto from = tangent(before.degrees);
    return std::lerp(before.pixels, next->pixels, (at - from) / (tangent(next->degrees) - from));
}

/// `first` and `last` are tangents of the edges.
void fill(MTLRasterizationRateSampleArray* samples, NSUInteger count, std::span<const Fineness> places, float first,
          float last) {
    for (NSUInteger i = 0; i < count; ++i) {
        const auto share = static_cast<float>(i) / static_cast<float>(count - 1);
        samples[i] = @(pixels_at(places, std::lerp(first, last, share)));
    }
}

}  // namespace

MTLSize HeadsetEyes::screen() {
    const auto points = [](float one, float other) {
        return static_cast<NSUInteger>(kPointsForTangent * (tangent(one) + tangent(other)));
    };
    return MTLSizeMake(points(kOutwards, kInwards), points(kUp, kDown), 0);
}

id<MTLRasterizationRateMap> HeadsetEyes::make_rates(id<MTLDevice> device) {
    constexpr NSUInteger kPlaces = 64;
    MTLRasterizationRateMapDescriptor* both = [MTLRasterizationRateMapDescriptor new];
    both.screenSize = screen();
    both.label = @"As a headset";
    for (NSUInteger eye = 0; eye < 2; ++eye) {
        MTLRasterizationRateLayerDescriptor* layer =
            [[MTLRasterizationRateLayerDescriptor alloc] initWithSampleCount:MTLSizeMake(kPlaces, kPlaces, 0)];
        const auto left = eye == 0 ? -tangent(kOutwards) : tangent(kInwards);
        const auto right = eye == 0 ? tangent(kInwards) : -tangent(kOutwards);
        fill(layer.horizontal, kPlaces, kAcross, left, right);
        fill(layer.vertical, kPlaces, kDownwards, -tangent(kUp), tangent(kDown));
        [both setLayer:layer atIndex:eye];
    }
    return [device newRasterizationRateMapWithDescriptor:both];
}

simd_float4x4 HeadsetEyes::clip_from_eye(std::size_t eye) {
    constexpr float kNear = 0.1F;
    const auto left = tangent(eye == 0 ? kOutwards : kInwards);
    const auto right = tangent(eye == 0 ? kInwards : kOutwards);
    const auto up = tangent(kUp);
    const auto down = tangent(kDown);
    return {{{2 / (left + right), 0, 0, 0},
             {0, 2 / (up + down), 0, 0},
             {(right - left) / (left + right), (up - down) / (up + down), 0, -1},
             {0, 0, kNear, 0}}};
}

}  // namespace vw::client
