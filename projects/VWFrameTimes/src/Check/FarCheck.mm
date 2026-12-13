#include <VWFrameTimes/Check/FarCheck.hpp>

#include <VWClient/Land/FarLandMaker.hpp>
#include <VWClient/Performance/RouteLand.hpp>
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
    LandSnapshot near;
    LandSurvey::Tiles far;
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
    int most = 0;
    /// Of a thousand pixels, how many differ so that somebody could see it.
    double seen = 0.0;
};

Apart apart(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b) {
    constexpr int kSeen = 8;
    Apart result;
    for (std::size_t i = 0; i < a.size(); i += 4) {
        int most = 0;
        for (std::size_t k = 0; k < 3; ++k) {
            most = std::max(most, std::abs(int{a[i + k]} - int{b[i + k]}));
        }
        result.most = std::max(result.most, most);
        result.seen += most > kSeen ? 4000.0 / static_cast<double>(a.size()) : 0.0;
    }
    return result;
}

}  // namespace

bool FarCheck::run(NSString* plan, NSURL* pictures) const {
    constexpr double kMostSeen = 1.0;
    const auto planet = planet_of(plan);
    FarView view{device_, library_, textures_, size_};
    const auto start_of = [](const char* name) {
        const auto& places = nature::Places::usual();
        const auto found = std::ranges::find(places, name, &nature::Places::Place::name);
        return position_of(globe::Place::above(found->direction, 0.0));
    };
    const auto peak = highest_near(planet, start_of("White Spine"));
    const auto foot = client::Scene{peak}.at({2500.0F, 0.0F, 2500.0F});
    const std::array places{std::pair{"shore", start_of("Cradle Shore")}, std::pair{"hills", start_of("Highwater")},
                            std::pair{"foot", foot}, std::pair{"mountain", peak}};
    bool is_good = true;
    for (const auto& [name, place] : places) {
        const auto here = above(planet, place);
        const auto grounds = around(device_, planet, here);
        const auto height = client::Scene{here}.from(here).y() + kEyeHeight;
        for (const float yaw : {0.0F, 90.0F, 180.0F, 270.0F}) {
            const FarView::Head head{{0.0F, height, 0.0F}, yaw, -5.0F};
            const auto save = [&](const char* which) {
                if (pictures != nil) {
                    const auto file = std::string{name} + "-" + std::to_string(static_cast<int>(yaw)) + "-" + which + ".png";
                    view.save([pictures URLByAppendingPathComponent:@(file.c_str())]);
                }
            };
            const auto before = view.draw(grounds.whole, head);
            save("before");
            const auto after = view.draw(grounds.now, head);
            save("after");
            const auto difference = apart(before, after);
            std::printf("%-9s %3.0f: %7zu corners, %7zu with all, at most %3d of 255 apart, %.2f of 1000 pixels by more than 8\n",
                        name, yaw, view.corners(grounds.now, head), view.corners(grounds.whole, head),
                        difference.most, difference.seen);
            is_good = is_good && difference.seen <= kMostSeen;
        }
    }
    return is_good;
}

}  // namespace vw::frame_times
