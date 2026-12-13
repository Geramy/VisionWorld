#include <VWFrameTimes/Check/FarCheck.hpp>

#include <VWClient/Land/FarLandMaker.hpp>
#include <VWClient/Performance/RouteLand.hpp>
#include <VWClientCore/Land/FarSight.hpp>
#include <VWClientCore/Land/HomeLand.hpp>
#include <VWFrameTimes/Check/FarView.hpp>
#include <VWNature/Planet/Places.hpp>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>
#include <string>

namespace vw::frame_times {
namespace {

using client::FarLand;
using client::WorldGround;
using nature::LandMaker;
using wire::WorldPosition;

constexpr float kEyeHeight = VW_FIGURE_EYE_HEIGHT;

LandMaker planet_of(NSString* file) {
    NSData* plan = [NSData dataWithContentsOfFile:file];
    const auto* bytes = static_cast<const std::byte*>(plan.bytes);
    return LandMaker{std::make_shared<const nature::PlanetGround>(std::span{bytes, plan.length})};
}

WorldPosition above(const LandMaker& planet, const WorldPosition& place) {
    return position_of(globe::Place::above(place_of(place).up(), double{std::max(planet.ground_at(place), 0.0F)}));
}

/// The highest place that land of kFar cells has around another.
WorldPosition highest_near(const LandMaker& planet, const WorldPosition& middle) {
    auto best = middle;
    auto highest = -std::numeric_limits<float>::infinity();
    for (const auto& id : client::FarSight::tiles_within(client::FarSight::kFarMetres, middle, OverviewTile::kFar)) {
        const auto tile = planet.tile(id);
        for (std::uint32_t i = 0; i < tile.heights().size(); ++i) {
            constexpr auto kSide = static_cast<std::uint32_t>(OverviewTile::kSamplesPerSide);
            if (tile.sample(i % kSide, i / kSide) > highest) {
                highest = tile.sample(i % kSide, i / kSide);
                best = position_of(globe::Place::above(id.direction_at(i % kSide, i / kSide), 0.0));
            }
        }
    }
    return best;
}

/// The same land with the corners that it would have if none were left out.
std::shared_ptr<const FarLand> whole(const FarLand& land) {
    auto all = std::make_shared<FarLand>();
    for (const auto& [id, patch] : land.patches) {
        auto finest = *patch;
        for (auto& block : finest.detail) {
            block.fill(INFINITY);
            block[0] = 0.0F;
            block[1] = client::FarSight::wide_from(id.level);
        }
        all->patches.emplace(id, std::make_shared<const client::FarPatch>(std::move(finest)));
    }
    return all;
}

struct Grounds {
    WorldGround now;
    WorldGround whole;
};

Grounds around(id<MTLDevice> device, const LandMaker& planet, const WorldPosition& here) {
    client::HomeLand home{planet, here};
    std::ignore = planet.ground_at(here);
    client::LandSnapshot near;
    client::LandSurvey::Tiles far;
    constexpr int kMostTries = 100;
    for (int tries = 0; tries < kMostTries; ++tries) {
        while (home.step()) {
        }
        planet.finish();
        if (auto land = home.take_land()) {
            near = std::move(*land);
        }
        if (auto tiles = home.take_tiles()) {
            far = std::move(*tiles);
            tries = 0;
        }
    }
    near.visit = 0;
    const client::Scene scene{here};
    const auto drawn = client::RouteLand::drawn(device, std::move(near));
    const auto land = client::FarLandMaker{device}.make(far);
    Grounds grounds{WorldGround{scene}, WorldGround{scene}};
    grounds.now.offer(land);
    // Another number of the land, as both are drawn by the same passes.
    grounds.whole.offer(land);
    grounds.whole.offer(whole(*land));
    for (auto* ground : {&grounds.now, &grounds.whole}) {
        ground->offer(drawn);
        ground->update(here);
    }
    return grounds;
}

struct Apart {
    /// Of a thousand pixels, how many differ so that somebody could see it.
    double seen = 0.0;
    /// And how many do so even when the land may be a pixel away from its place.
    double moved = 0.0;
};

Apart apart(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b, std::size_t width) {
    constexpr int kSeen = 8;
    const auto is_like = [&](std::size_t i, std::size_t k) {
        int most = 0;
        for (std::size_t color = 0; color < 3; ++color) {
            most = std::max(most, std::abs(int{a[4 * i + color]} - int{b[4 * k + color]}));
        }
        return most <= kSeen;
    };
    const auto pixels = a.size() / 4;
    const auto share = 1000.0 / static_cast<double>(pixels);
    Apart result;
    for (std::size_t i = width + 1; i + width + 1 < pixels; ++i) {
        if (is_like(i, i)) {
            continue;
        }
        result.seen += share;
        const auto is_in_row = [&](std::size_t k) { return is_like(i, k - 1) || is_like(i, k) || is_like(i, k + 1); };
        result.moved += is_in_row(i - width) || is_in_row(i) || is_in_row(i + width) ? 0.0 : share;
    }
    return result;
}

}  // namespace

bool FarCheck::run(NSString* plan, NSURL* pictures) const {
    constexpr double kMostMoved = 0.5;
    const auto planet = planet_of(plan);
    FarView view{device_, library_, textures_, size_};
    const auto start_of = [](const char* name) {
        const auto& places = nature::Places::usual();
        const auto found = std::ranges::find(places, name, &nature::Places::Place::name);
        return position_of(globe::Place::above(found->direction, 0.0));
    };
    const std::array places{std::pair{"shore", start_of("Cradle Shore")}, std::pair{"hills", start_of("Highwater")},
                            std::pair{"mountain", highest_near(planet, start_of("White Spine"))}};
    bool is_good = true;
    for (const auto& [name, place] : places) {
        const auto here = above(planet, place);
        const auto grounds = around(device_, planet, here);
        const auto ground = client::Scene{here}.from(here).y();
        const auto compare = [&](const FarView::Head& head, const std::string& picture) {
            const auto draw = [&](const WorldGround& land, const char* which) {
                auto pixels = view.draw(land, head);
                if (pictures != nil && !picture.empty()) {
                    view.save([pictures URLByAppendingPathComponent:@((picture + which).c_str())]);
                }
                return pixels;
            };
            const auto all = draw(grounds.whole, "-all.png");
            const auto difference = apart(all, draw(grounds.now, "-now.png"), view.width());
            is_good = is_good && difference.moved <= kMostMoved;
            return difference;
        };
        for (const bool is_high : {false, true}) {
            const auto title = std::string{name} + (is_high ? " 100 m up" : "");
            for (const float yaw : {0.0F, 90.0F, 180.0F, 270.0F}) {
                const FarView::Head head{{0.0F, ground + (is_high ? 100.0F : kEyeHeight), 0.0F}, yaw, is_high ? -12.0F : -5.0F};
                const auto difference = compare(head, std::string{name} + (is_high ? "-high-" : "-") + std::to_string(static_cast<int>(yaw)));
                std::printf("%-18s %3.0f: %7zu corners, %7zu with all; %.3f of 1000 pixels differ, %.3f more than a pixel away\n",
                            title.c_str(), yaw, view.corners(grounds.now, head), view.corners(grounds.whole, head),
                            difference.seen, difference.moved);
            }
            // When each picture on the way looks as with all corners, nothing jumps.
            constexpr int kSteps = 60;
            const float step = is_high ? 12.0F : 3.0F;
            Apart worst;
            for (int i = 1; i <= kSteps; ++i) {
                const auto up = ground + (is_high ? 100.0F : 20.0F);
                const auto difference = compare({{0.0F, up, -step * static_cast<float>(i)}, 0.0F, -8.0F}, "");
                worst = {std::max(worst.seen, difference.seen), std::max(worst.moved, difference.moved)};
            }
            std::printf("%-18s on a way of %.0f m: %.3f of 1000 pixels differ at most, %.3f more than a pixel away\n",
                        title.c_str(), step * kSteps, worst.seen, worst.moved);
        }
    }
    return is_good;
}

}  // namespace vw::frame_times
