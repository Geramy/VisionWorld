#include <VWClientCore/Map/LandSurvey.hpp>

#include "../World/Cities.hpp"

#include <VWClientCore/Land/FarSight.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <vector>

namespace vw::client {
namespace {

const wire::WorldPosition kHere = kCities.place(-1, 0, {900, 0, 100});

wire::WorldPosition east_of_here(int kilometres) {
    return moved_by(kHere, {static_cast<float>(kilometres) * 1'000.0F, 0, 0});
}

class LandSurveyTest : public testing::Test {
protected:
    static packets::VWLandOverviewPacket land(const globe::PieceId& tile, std::uint32_t version) {
        return packets::VWLandOverviewPacket{std::make_shared<const OverviewTile>(
            tile, version, std::vector<std::int32_t>(TerrainChunk::kSampleCount))};
    }

    /// Answers every question, and returns them.
    std::vector<LandSurvey::Question> answer_all(std::uint32_t version = 1) {
        std::vector<LandSurvey::Question> asked;
        while (const auto question = survey_.next()) {
            asked.push_back(*question);
            survey_.take(question->known_version == version
                             ? packets::VWLandOverviewPacket{question->tile}
                             : land(question->tile, version));
        }
        return asked;
    }

    LandSurvey survey_;
};

TEST_F(LandSurveyTest, AsksNothingWhileTheMapIsClosed) {
    EXPECT_FALSE(survey_.next());
    survey_.look_at(MapView{kHere});
    EXPECT_TRUE(survey_.next());
    survey_.look_at(std::nullopt);
    EXPECT_FALSE(survey_.next());
}

TEST_F(LandSurveyTest, AsksForCoarseTilesFirstAndForTheMiddleBeforeTheRim) {
    survey_.look_at(MapView{kHere, 1'200.0F});
    const auto asked = answer_all();
    const auto first_near = std::ranges::find(
        asked, OverviewTile::kNear, [](const auto& question) { return question.tile.level; });
    ASSERT_NE(first_near, asked.end());
    EXPECT_EQ(first_near->tile, LandSpot::at(kHere, OverviewTile::kNear).piece);
    EXPECT_EQ(first_near - asked.begin(), 4) << "four coarse tiles meet near here";
    EXPECT_TRUE(std::all_of(first_near, asked.end(), [](const auto& question) {
        return question.tile.level == OverviewTile::kNear;
    }));
    EXPECT_EQ(survey_.tiles().size(), asked.size());
}

TEST_F(LandSurveyTest, TheWholeViewNeedsFewTiles) {
    for (const auto reach : {300.0F, 2'200.0F, 2'201.0F, 16'000.0F}) {
        LandSurvey survey;
        survey.look_at(MapView{kHere, reach});
        auto count = 0U;
        while (const auto question = survey.next()) {
            survey.take(packets::VWLandOverviewPacket{question->tile});
            ++count;
        }
        EXPECT_GE(count, 1U);
        EXPECT_LE(count, 34U) << reach;
    }
}

TEST_F(LandSurveyTest, AsksAgainWhenTheMapOpensAgain) {
    survey_.look_at(MapView{kHere});
    const auto first = answer_all();
    const auto changes = survey_.change_count();
    survey_.look_at(MapView{kHere});
    EXPECT_FALSE(survey_.next()) << "still open";

    survey_.look_at(std::nullopt);
    survey_.look_at(MapView{kHere});
    const auto second = answer_all();
    EXPECT_EQ(second.size(), first.size());
    EXPECT_EQ(second.front().known_version, 1U);
    EXPECT_EQ(survey_.change_count(), changes) << "nothing was new";
}

TEST_F(LandSurveyTest, ATileThatDoesNotExistIsAskedForOnce) {
    survey_.look_at(MapView{kHere});
    const auto question = *survey_.next();
    survey_.take(packets::VWLandOverviewPacket{question.tile});
    EXPECT_NE(survey_.next()->tile, question.tile);
    EXPECT_TRUE(survey_.tiles().empty());
}

TEST_F(LandSurveyTest, AsksForWhatThePlayerSeesAfterWhatTheMapShows) {
    survey_.stand_at(kHere);
    survey_.look_at(MapView{kHere, 1'200.0F});
    const auto asked = answer_all();
    const auto map_only = FarSight::tiles_within(1'200.0F, kHere, OverviewTile::kNear).size() + 4;
    EXPECT_EQ(asked[map_only - 1].tile.level, OverviewTile::kNear);
    EXPECT_EQ(asked[map_only].tile.level, OverviewTile::kFar);
    EXPECT_EQ(asked.size(), FarSight::tiles_around(kHere).size());

    survey_.stand_at(moved_by(kHere, {-5, 0, 0}));
    EXPECT_FALSE(survey_.next()) << "still on the same tile";
    survey_.stand_at(moved_by(kHere, {-5'000, 0, 0}));
    EXPECT_TRUE(survey_.next());
}

TEST_F(LandSurveyTest, KeepsWhatThePlayerSeesWhileTheMapIsFarAway) {
    survey_.stand_at(kHere);
    answer_all();
    for (auto x = 0; x < 20; ++x) {
        survey_.look_at(MapView{east_of_here(100 + x * 5), 2'200.0F});
        answer_all();
    }
    for (const auto& tile : FarSight::tiles_around(kHere)) {
        EXPECT_TRUE(survey_.tiles().contains(tile));
    }
    EXPECT_LE(survey_.tiles().size(), LandSurvey::kMaxTiles);
}

TEST_F(LandSurveyTest, ForgetsTilesFarFromWhereTheMapIs) {
    for (auto x = 0; x < 40; ++x) {
        survey_.look_at(MapView{east_of_here(x * 3), 1'500.0F});
        answer_all();
        EXPECT_LE(survey_.tiles().size(), LandSurvey::kMaxTiles);
    }
    EXPECT_TRUE(survey_.tiles().contains(LandSpot::at(east_of_here(39 * 3), OverviewTile::kNear).piece));
    EXPECT_FALSE(survey_.tiles().contains(LandSpot::at(kHere, OverviewTile::kNear).piece));
}

}  // namespace
}  // namespace vw::client
