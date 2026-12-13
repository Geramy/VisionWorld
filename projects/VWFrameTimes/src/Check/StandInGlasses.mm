#include <VWFrameTimes/Check/StandInGlasses.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <array>
#include <cmath>

namespace vw::frame_times {
namespace {

using avatar::Vector3;
using client::PersonFile;
using client::ThingMesh;

constexpr Vector3 kLow{-0.08F, -0.04F, -0.13F};
constexpr Vector3 kSize{0.16F, 0.08F, 0.17F};
constexpr std::uint16_t kFrame = 0;
constexpr std::uint16_t kLens = 1;

/// As folded() in tools/avatar/packing/person_file.py.
std::array<std::int16_t, 2> folded(const Vector3& way) {
    const auto sum = std::abs(way.x) + std::abs(way.y) + std::abs(way.z);
    auto x = way.x / sum;
    auto y = way.y / sum;
    if (way.z < 0.0F) {
        const auto old = x;
        x = (1.0F - std::abs(y)) * (x < 0.0F ? -1.0F : 1.0F);
        y = (1.0F - std::abs(old)) * (y < 0.0F ? -1.0F : 1.0F);
    }
    return {static_cast<std::int16_t>(std::lround(x * 32767.0F)), static_cast<std::int16_t>(std::lround(y * 32767.0F))};
}

class Maker {
public:
    explicit Maker(int steps) : steps_(steps) {}

    /// A round wire along points, closed when the last is to meet the first.
    void wire(const std::vector<Vector3>& way, float thick, bool is_closed) {
        constexpr int kSides = 6;
        const auto first = level_.points.size();
        const auto count = way.size();
        for (std::size_t i = 0; i < count; ++i) {
            const auto& before = way[is_closed ? (i + count - 1) % count : i - (i > 0 ? 1 : 0)];
            const auto& after = way[is_closed ? (i + 1) % count : i + (i + 1 < count ? 1 : 0)];
            const auto along = client::body::unit(after - before);
            const auto side = client::body::unit(client::body::cross(along, {0.12F, 0.9F, 0.4F}));
            const auto up = client::body::cross(side, along);
            for (int k = 0; k < kSides; ++k) {
                const auto angle = client::body::kFullTurn * static_cast<float>(k) / kSides;
                const auto out = side * std::cos(angle) + up * std::sin(angle);
                point(way[i] + out * thick, out, kFrame);
            }
        }
        for (std::size_t i = 0; i + (is_closed ? 0 : 1) < count; ++i) {
            for (std::size_t k = 0; k < kSides; ++k) {
                const auto a = first + i * kSides;
                const auto b = first + (i + 1) % count * kSides;
                const auto next = (k + 1) % kSides;
                for (const auto corner : {a + k, b + k, b + next, a + k, b + next, a + next}) {
                    level_.solid.push_back(static_cast<std::uint16_t>(corner));
                }
            }
        }
    }

    void eye(float x) {
        constexpr float kWide = 0.023F;
        std::vector<Vector3> rim;
        const auto middle = level_.points.size();
        point({x, 0.0F, 0.02F}, {0, 0, 1}, kLens);
        for (int i = 0; i < steps_; ++i) {
            const auto angle = client::body::kFullTurn * static_cast<float>(i) / static_cast<float>(steps_);
            rim.push_back({x + kWide * std::cos(angle), kWide * std::sin(angle), 0.02F});
            point(rim.back(), {0, 0, 1}, kLens);
        }
        for (int i = 0; i < steps_; ++i) {
            for (const auto corner : {0, 1 + i, 1 + (i + 1) % steps_}) {
                level_.soft.push_back(static_cast<std::uint16_t>(middle + static_cast<std::size_t>(corner)));
            }
        }
        wire(rim, 0.0018F, true);
    }

    [[nodiscard]] ThingMesh::Level take() { return std::move(level_); }

private:
    void point(const Vector3& place, const Vector3& normal, std::uint16_t surface) {
        const auto share = [](float metres, float low, float size) {
            return static_cast<std::uint16_t>(std::lround((metres - low) / size * 65535.0F));
        };
        level_.points.push_back({.place = {share(place.x, kLow.x, kSize.x), share(place.y, kLow.y, kSize.y),
                                           share(place.z, kLow.z, kSize.z)},
                                 .surface = surface,
                                 .normal = folded(normal),
                                 .uv = {},
                                 .bones = {},
                                 .weights = {},
                                 .tint = {surface == kLens ? std::array<std::uint8_t, 3>{70, 80, 90}
                                                           : std::array<std::uint8_t, 3>{200, 40, 30}},
                                 .shade = 255});
    }

    int steps_;
    ThingMesh::Level level_;
};

ThingMesh::Level level(int steps) {
    Maker maker{steps};
    for (const auto side : {-1.0F, 1.0F}) {
        maker.eye(side * 0.033F);
        maker.wire({{side * 0.056F, 0.005F, 0.02F}, {side * 0.07F, 0.005F, 0.012F}, {side * 0.074F, 0.0F, -0.1F},
                    {side * 0.074F, -0.02F, -0.12F}},
                   0.0018F, false);
    }
    maker.wire({{-0.01F, 0.004F, 0.02F}, {0.0F, 0.008F, 0.022F}, {0.01F, 0.004F, 0.02F}}, 0.0018F, false);
    return maker.take();
}

}  // namespace

client::WearableThing stand_in_glasses() {
    const auto surface = [](float roughness) {
        return VWPersonSurface{.kind = VWPersonCloth,
                               .color = {VWPeopleNoPicture, 0},
                               .slope = {VWPeopleNoPicture, 0},
                               .roughness = roughness,
                               .part = 0,
                               .metres = {1, 1},
                               .usual = {1, 1, 1}};
    };
    return {.mesh = {.low = kLow, .size = kSize, .levels = {level(24), level(12), level(6)}, .surface_count = 2},
            .surfaces = {surface(0.4F), surface(0.1F)},
            .point = avatar::BodyPoint::Face};
}

}  // namespace vw::frame_times
