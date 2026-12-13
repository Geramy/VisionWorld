#include <VWClientCore/Map/CityMap.hpp>
#include <VWClientCore/Map/CitySurvey.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <memory>
#include <vector>

namespace vw::client {
namespace {

using land::CityUse;

const wire::WorldPosition kHere{5, -3, wire::Vec3{900, 0, 100}};

class CitySurveyTest : public testing::Test {
protected:
    static CitySurvey::Uses all(const land::CitySquare& square, CityUse use) {
        auto uses = std::make_shared<land::CityUses>();
        uses->square = square;
        uses->uses.fill(use);
        return uses;
    }

    CitySurvey survey_;
    TimePoint now_{std::chrono::hours{1}};
};

TEST_F(CitySurveyTest, AsksOnlyWhileTheMapIsOpen) {
    EXPECT_FALSE(survey_.next(now_));
    survey_.look_at(MapView{kHere});
    EXPECT_EQ(survey_.next(now_), land::CitySquare::around({5, -3}));
    survey_.look_at(std::nullopt);
    EXPECT_FALSE(survey_.next(now_ + std::chrono::minutes{1}));
}

TEST_F(CitySurveyTest, AsksAgainWhenNoAnswerComesAndWhenItIsOld) {
    survey_.look_at(MapView{kHere});
    ASSERT_TRUE(survey_.next(now_));
    EXPECT_FALSE(survey_.next(now_));
    now_ += CitySurvey::kTimeToWait;
    const auto square = survey_.next(now_);
    ASSERT_TRUE(square);

    survey_.take(all(*square, CityUse::Free), now_);
    now_ += CitySurvey::kTimeToWait;
    EXPECT_FALSE(survey_.next(now_));
    now_ += CitySurvey::kTimeToTrust;
    EXPECT_TRUE(survey_.next(now_));
}

TEST_F(CitySurveyTest, OneAnswerCoversTheWidestMap) {
    for (const auto x : {0.0F, 1'023.0F}) {
        const MapView widest{{5, -3, wire::Vec3{x, 0, x}}, MapView::kFurthestMetres};
        CitySurvey survey;
        survey.look_at(widest);
        const auto square = survey.next(now_);
        ASSERT_TRUE(square);
        survey.take(all(*square, CityUse::Free), now_);
        EXPECT_FALSE(survey.next(now_ + CitySurvey::kTimeToWait));
    }
}

TEST_F(CitySurveyTest, AsksAtOnceWhenTheMapIsPulledBeyondWhatIsKnown) {
    survey_.look_at(MapView{kHere});
    survey_.take(all(*survey_.next(now_), CityUse::Free), now_);
    now_ += CitySurvey::kTimeToWait;
    survey_.look_at(MapView{{6, -3, wire::Vec3{0, 0, 0}}});
    EXPECT_FALSE(survey_.next(now_));
    survey_.look_at(MapView{{60, -3, wire::Vec3{0, 0, 0}}});
    EXPECT_EQ(survey_.next(now_), land::CitySquare::around({60, -3}));
}

TEST_F(CitySurveyTest, TheMapShowsOwnLandAboveAll) {
    const auto square = land::CitySquare::around({0, 0});
    std::vector<land::OwnArea> own(2);
    own[0].place = {90, 9};
    own[1].place = {2, 1};
    const CityMap map{*all(square, CityUse::Owned), own};
    EXPECT_EQ(map.look_of({2, 1}), CityLook::Own);
    EXPECT_EQ(map.look_of({1, 2}), CityLook::Taken);
    EXPECT_EQ(map.look_of({90, 9}), CityLook::Unknown) << "too far away";

    EXPECT_EQ(map.first(), square.corner);
    ASSERT_EQ(map.looks().size(), std::size_t{CityMap::kPerSide} * CityMap::kPerSide);
    EXPECT_EQ(map.looks()[21 * CityMap::kPerSide + 22], CityLook::Own) << "rows go along z";
}

}  // namespace
}  // namespace vw::client
