#include <VWFrameTimes/Check/LineCheck.hpp>

#include <VWClient/Performance/RouteLand.hpp>
#include <VWClient/Performance/RouteView.hpp>
#include <VWClient/Render/KeptGroundTypes.h>
#include <VWClient/Terrain/PreviewTerrain.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <optional>
#include <tuple>

namespace vw::frame_times {
namespace {

using client::FramePart;
using client::FrameParts;
using client::RouteStop;

/// Bands around the player, each wider than the one inside it by the same share, and so many of them
/// from one edge to the next.
constexpr int kPerRing = 10;
constexpr int kEdges = 4;
constexpr std::size_t kBands = (kEdges + 1) * kPerRing;

constexpr auto kGround = FrameParts::only(FramePart::Land).with(FramePart::GroundPictures);
constexpr auto kKept = kGround.with(FramePart::KeptGround).with(FramePart::SoftLand);

/// Where a pixel of the left eye meets the ground, in cells along the pieces.
class SeenGround {
public:
    SeenGround(const RouteStop& stop, client::RoutePicture::Size size)
        : view_(client::RouteView::uniforms(stop, FrameParts::all(), size).views[0]), size_(size) {
        const auto head = client::RouteView::world_from_head(stop).columns[3];
        here_ = cells_at({head.x, head.y, head.z});
    }

    /// The larger of how far it is along x and along z. Nothing for the sky.
    [[nodiscard]] std::optional<double> cells_away(std::size_t column, std::size_t row) const {
        const simd_float4 clip{(static_cast<float>(column) + 0.5F) / static_cast<float>(size_.width) * 2.0F - 1.0F,
                               1.0F - (static_cast<float>(row) + 0.5F) / static_cast<float>(size_.height) * 2.0F, 0.5F,
                               1.0F};
        const auto far = simd_mul(view_.world_from_clip, clip);
        const auto direction = simd_normalize(far.xyz / far.w - view_.eye_position);
        if (direction.y > -0.02F) {
            return std::nullopt;
        }
        auto place = view_.eye_position;
        for (int step = 0; step < 8; ++step) {
            const auto above = view_.eye_position.y - client::PreviewTerrain::height_at(place.x, place.z) -
                               client::RouteLand::kLiftMetres;
            place = view_.eye_position + direction * (above / -direction.y);
        }
        const auto there = cells_at(place);
        return std::max(std::abs(there[0] - here_[0]), std::abs(there[1] - here_[1]));
    }

private:
    [[nodiscard]] static std::array<double, 2> cells_at(simd_float3 place) {
        const auto spot = LandSpot::at(client::RouteLand::scene().at({place.x, place.y, place.z}));
        constexpr auto kCells = double{globe::PieceId::kCells};
        return {spot.piece.column * kCells + double{spot.column}, spot.piece.row * kCells + double{spot.row}};
    }

    VWViewUniforms view_;
    client::RoutePicture::Size size_;
    std::array<double, 2> here_{};
};

int green(const std::vector<std::uint8_t>& pixels, std::size_t pixel) {
    return pixels[pixel * 4 + 1];
}

}  // namespace

LineCheck::LineCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::RoutePicture::Size size)
    : queue_([device newCommandQueue]), picture_(device, library, resources, size), size_(size) {}

LineCheck::Pixels LineCheck::draw(const RouteStop& stop, FrameParts parts) {
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    picture_.encode(commands, stop, parts);
    [commands commit];
    return picture_.targets().read(queue_);
}

void LineCheck::add(std::span<Band> bands, const RouteStop& stop, NSURL* picture) {
    // This one first, as the first picture of a stop makes all pictures of the ground.
    const auto kept = draw(stop, kKept);
    if (picture != nil) {
        picture_.targets().save(queue_, picture);
    }
    const auto worked_out = draw(stop, kGround);
    constexpr std::size_t kEvery = 3;
    const SeenGround ground{stop, size_};
    for (std::size_t row = 0; row + 1 < size_.height; row += kEvery) {
        for (std::size_t column = 0; column + 1 < size_.width; column += kEvery) {
            const auto away = ground.cells_away(column, row);
            if (!away) {
                continue;
            }
            const auto band = std::floor((std::log2(*away / double{VW_KEPT_REACH_CELLS}) + 1.0) * kPerRing);
            if (band < 0.0 || band >= static_cast<double>(kBands)) {
                continue;
            }
            const auto pixel = row * size_.width + column;
            const auto look = [&](Look& seen, const Pixels& pixels) {
                const auto here = green(pixels, pixel);
                seen.brightness += here;
                seen.contrast += std::abs(here - green(pixels, pixel + 1)) +
                                 std::abs(here - green(pixels, pixel + size_.width));
            };
            auto& there = bands[static_cast<std::size_t>(band)];
            look(there.kept, kept);
            look(there.worked_out, worked_out);
        }
    }
}

bool LineCheck::run(NSURL* folder) {
    constexpr double kBrightness = 0.01;
    /// Before the rings went over into each other softly, the worst was 0.5.
    constexpr double kContrast = 0.08;
    constexpr std::size_t kSteps = 6;
    /// Six metres a second, 90 pictures a second.
    constexpr float kStepMetres = 6.0F / 90.0F;
    constexpr std::size_t kPicturesBetween = 6;
    const std::array grounds{
        RouteStop{.name = "grass", .x = 0, .z = 0, .yaw = 0, .pitch = -30, .land = RouteStop::Land::Server},
        RouteStop{.name = "sand", .x = 60, .z = 0, .yaw = -90, .pitch = -30, .land = RouteStop::Land::Server},
        RouteStop{.name = "slope", .x = 0, .z = -60, .yaw = 0, .pitch = -20, .land = RouteStop::Land::Server}};
    bool is_good = true;
    for (const auto& ground : grounds) {
        std::array<Band, kBands> bands;
        // Away from the last one, so that this one begins with everything there.
        std::ignore = draw(ground, kKept);
        // One stop that moves, so the pictures of the ground follow as they do for somebody who runs.
        auto way = ground;
        const auto turn = ground.yaw * std::numbers::pi_v<float> / 180.0F;
        for (std::size_t step = 0; step < kSteps; ++step) {
            for (std::size_t i = 0; step > 0 && i < kPicturesBetween; ++i) {
                way.x -= std::sin(turn) * kStepMetres;
                way.z -= std::cos(turn) * kStepMetres;
                std::ignore = draw(way, kKept);
            }
            NSString* name = [NSString stringWithFormat:@"%s-%zu.png", ground.name, step];
            add(bands, way, folder == nil ? nil : [folder URLByAppendingPathComponent:name]);
        }
        for (int i = 0; i < static_cast<int>(kBands); ++i) {
            const auto& band = bands[static_cast<std::size_t>(i)];
            std::printf("%-6s %6.2f cells: brightness %.3f, contrast %.3f\n", ground.name,
                        double{VW_KEPT_REACH_CELLS} * std::exp2((i + 0.5) / kPerRing - 1.0), band.brightness(),
                        band.contrast());
        }
        for (int edge = 1; edge <= kEdges; ++edge) {
            const auto& inside = bands[static_cast<std::size_t>(edge * kPerRing - 1)];
            const auto& outside = bands[static_cast<std::size_t>(edge * kPerRing)];
            const auto brightness = std::abs(inside.brightness() - outside.brightness());
            const auto contrast = std::abs(inside.contrast() - outside.contrast());
            const bool is_seen = brightness > kBrightness || contrast > kContrast;
            std::printf("%-6s edge %5.1f cells away: brightness changes by %.1f %%, contrast by %.1f %%%s\n", ground.name,
                        double{VW_KEPT_REACH_CELLS} * std::exp2(edge - 1), brightness * 100.0, contrast * 100.0,
                        is_seen ? ", A LINE" : "");
            is_good = is_good && !is_seen;
        }
    }
    return is_good;
}

}  // namespace vw::frame_times
