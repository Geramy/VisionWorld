#include "../World/Cities.hpp"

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

const wire::WorldPosition kHere = kCities.place(5, -3, {900, 0, 100});

class CitySurveyTest : public testing::Test {
protected:
    static CitySurvey::Uses nothing() { return std::make_shared<const land::CityUses>(); }

    CitySurvey survey_;
    TimePoint now_{std::chrono::hours{1}};
};

TEST_F(CitySurveyTest, AsksOnlyWhileTheMapIsOpen) {
    EXPECT_FALSE(survey_.next(now_));
    survey_.look_at(MapView{kHere});
    const auto question = survey_.next(now_);
    ASSERT_TRUE(question);
    EXPECT_EQ(question->around, kHere);
    EXPECT_GT(static_cast<float>(question->metres), MapView{kHere}.reach() + 724.0F) << "corners of cities count too";
    survey_.look_at(std::nullopt);
    EXPECT_FALSE(survey_.next(now_ + std::chrono::minutes{1}));
}

TEST_F(CitySurveyTest, AsksAgainWhenNoAnswerComesAndWhenItIsOld) {
    survey_.look_at(MapView{kHere});
    ASSERT_TRUE(survey_.next(now_));
    EXPECT_FALSE(survey_.next(now_));
    now_ += CitySurvey::kTimeToWait;
    ASSERT_TRUE(survey_.next(now_));

    survey_.take(nothing(), now_);
    now_ += CitySurvey::kTimeToWait;
    EXPECT_FALSE(survey_.next(now_));
    now_ += CitySurvey::kTimeToTrust;
    EXPECT_TRUE(survey_.next(now_));
}

TEST_F(CitySurveyTest, OneAnswerCoversTheWidestMap) {
    for (const auto x : {0.0F, 1'023.0F}) {
        const MapView widest{kCities.place(5, -3, {x, 0, x}), MapView::kFurthestMetres};
        CitySurvey survey;
        survey.look_at(widest);
        ASSERT_TRUE(survey.next(now_));
        survey.take(nothing(), now_);
        EXPECT_FALSE(survey.next(now_ + CitySurvey::kTimeToWait));
    }
}

TEST_F(CitySurveyTest, AsksAtOnceWhenTheMapIsPulledBeyondWhatIsKnown) {
    survey_.look_at(MapView{kHere});
    ASSERT_TRUE(survey_.next(now_));
    survey_.take(nothing(), now_);
    now_ += CitySurvey::kTimeToWait;
    survey_.look_at(MapView{kCities.place(6, -3, {0, 0, 0})});
    EXPECT_FALSE(survey_.next(now_));
    survey_.look_at(MapView{kCities.place(60, -3, {0, 0, 0})});
    EXPECT_TRUE(survey_.next(now_));
}

TEST_F(CitySurveyTest, TheMapShowsOwnLandAboveAll) {
    const land::CityUses uses{.cities = {{kCities.at(0, 0), CityUse::KeptForAll},
                                         {kCities.at(2, 1), CityUse::Owned},
                                         {kCities.at(1, 2), CityUse::Owned},
                                         {kCities.at(5, 5), CityUse::PartlyFree}}};
    std::vector<land::OwnArea> own(2);
    own[0].place = kCities.at(9, 9);
    own[1].place = kCities.at(2, 1);
    const std::vector<CityMap::City> expected{{kCities.at(0, 0), CityLook::KeptForAll},
                                              {kCities.at(2, 1), CityLook::Own},
                                              {kCities.at(1, 2), CityLook::Taken},
                                              {kCities.at(5, 5), CityLook::PartlyFree}};
    EXPECT_EQ(CityMap::of(uses, own).cities, expected);
}

}  // namespace
}  // namespace vw::client
