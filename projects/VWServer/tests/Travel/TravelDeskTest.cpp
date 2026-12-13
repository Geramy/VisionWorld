#include <VWServer/Travel/TravelDesk.hpp>

#include <VWServer/World/MoveValidator.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>
#include <vector>

namespace vw::server {
namespace {

using namespace std::chrono_literals;
using packets::TravelResult;
using packets::VWTravelRequestPacket;

class TravelDeskTest : public testing::Test {
protected:
    wire::WorldPosition from_spawn(float x, float z) const {
        return moved_by(rules_.spawn, {x, 0.0F, z});
    }

    packets::VWTravelAnswerPacket ask(const VWTravelRequestPacket& request) {
        return desk_.answer(ada_, request, sessions_, land_, {may_enter_, may_visit_}, now_);
    }
    packets::VWTravelAnswerPacket ask_for(const wire::WorldPosition& place) {
        return ask(VWTravelRequestPacket::to_place(1, 0, place));
    }

    static float flat_distance(const wire::WorldPosition& a, const wire::WorldPosition& b) {
        const auto way = offset_between(a, b);
        return length({way.x(), 0.0F, way.z()});
    }

    void expect_good_ground(const wire::WorldPosition& place) {
        EXPECT_NEAR(height_of(place), land_.height_at(place), 0.001F);
        EXPECT_GE(height_of(place), kSeaLevelMetres);
        const auto east = land_.height_at(moved_by(place, {0.5F, 0, 0}));
        EXPECT_LE(std::abs(east - height_of(place)), 0.4F);
    }

    /// Gives a piece of land far from the start the heights that `centimetres(column)` tells,
    /// and returns the place in its middle.
    template <typename Heights>
    wire::WorldPosition shape(Heights&& centimetres) {
        const auto piece = globe::PieceId::containing(place_of(from_spawn(2'000, -3'000)).up(),
                                                      globe::PieceId::kFinest);
        std::vector<std::int32_t> heights;
        for (std::size_t i = 0; i < TerrainChunk::kSampleCount; ++i) {
            heights.push_back(centimetres(static_cast<std::int32_t>(i % TerrainChunk::kSamplesPerSide)));
        }
        land_.reshape(piece, std::move(heights));
        return position_of(globe::Place::above(piece.direction_at(kMiddle, kMiddle), 0.0));
    }

    static constexpr std::int32_t kMiddle = 64;

    WorldRules rules_;
    StandingPlace::MayEnter may_enter_ = [](const auto&) { return true; };
    TravelPermits::MayVisit may_visit_ = [](const auto&) { return false; };
    LandStore land_{rules_.land};
    TravelDesk desk_{rules_};
    SessionTable sessions_;
    TimePoint now_{1h};
    PlayerSession& ada_ = sessions_.join(PeerId{1}, "Ada", rules_.spawn, now_);
};

TEST_F(TravelDeskTest, StandsOnTheGroundAtTheNewPlace) {
    const auto wanted = shape([](std::int32_t column) { return 700 + 5 * column; });
    const auto answer = ask(VWTravelRequestPacket::to_place(7, 0, wanted));
    ASSERT_EQ(answer.result(), TravelResult::Granted);
    EXPECT_EQ(answer.request(), 7U);
    EXPECT_LT(flat_distance(answer.position(), wanted), 0.01F);
    EXPECT_NEAR(height_of(answer.position()), 10.2F, 0.01F);
    expect_good_ground(answer.position());
    EXPECT_EQ(length(offset_between(ada_.avatar().position(), answer.position())), 0.0F);
}

TEST_F(TravelDeskTest, StepsAsideFromASteepPlaceAndNeverStandsOnOne) {
    const auto steep = shape([](std::int32_t column) {
        return 1'000 + 150 * std::clamp(column - (kMiddle - 4), 0, 8);
    });
    const auto answer = ask_for(steep);
    ASSERT_EQ(answer.result(), TravelResult::Granted);
    EXPECT_GT(flat_distance(answer.position(), steep), 3.0F);
    expect_good_ground(answer.position());

    now_ += 10s;
    const auto only_steep = shape([](std::int32_t column) { return 150 * column; });
    EXPECT_EQ(ask_for(only_steep).result(), TravelResult::NowhereToStand);
}

TEST_F(TravelDeskTest, RefusesTheSeaAndStaysWhereThePlayerWas) {
    const auto sea = shape([](std::int32_t) { return -3'000; });
    EXPECT_EQ(ask_for(sea).result(), TravelResult::NowhereToStand);
    EXPECT_EQ(flat_distance(ada_.avatar().position(), rules_.spawn), 0.0F);
}

TEST_F(TravelDeskTest, StopsAtTheBorderOfClosedLand) {
    const auto border = from_spawn(40, 0);
    may_enter_ = [&](const auto& place) { return offset_between(border, place).x() < 0.0F; };
    EXPECT_EQ(ask_for(from_spawn(400, 0)).result(), TravelResult::NotAllowed);
    EXPECT_EQ(flat_distance(ada_.avatar().position(), rules_.spawn), 0.0F);

    now_ += 10s;
    ASSERT_EQ(ask_for(border).result(), TravelResult::Granted) << "right beside it is fine";
    EXPECT_TRUE(may_enter_(ada_.avatar().position()));
}

TEST_F(TravelDeskTest, HasAWaitBetweenTravelsAndAShortOneAfterANo) {
    EXPECT_EQ(ask_for(from_spawn(30, 0)).result(), TravelResult::Granted);
    now_ += 4s;
    EXPECT_EQ(ask_for(from_spawn(0, 0)).result(), TravelResult::TooSoon);
    now_ += 1s;
    EXPECT_EQ(ask(VWTravelRequestPacket::to_person(1, 0, PlayerId{99})).result(),
              TravelResult::PersonNotHere);
    EXPECT_EQ(ask_for(from_spawn(0, 0)).result(), TravelResult::TooSoon);
    now_ += 500ms;
    EXPECT_EQ(ask_for(from_spawn(0, 0)).result(), TravelResult::Granted);
}

TEST_F(TravelDeskTest, GoesNextToAPersonAndNotOnTopOfAnyone) {
    const auto& grace = sessions_.join(PeerId{2}, "Grace", from_spawn(30, 0), now_);
    const auto answer = ask(VWTravelRequestPacket::to_person(1, 0, grace.player()));
    ASSERT_EQ(answer.result(), TravelResult::Granted);
    const auto distance = flat_distance(answer.position(), grace.avatar().position());
    EXPECT_GE(distance, 1.5F);
    EXPECT_LE(distance, 2.0F);

    sessions_.has_moved(ada_);
    auto& linus = sessions_.join(PeerId{3}, "Linus", from_spawn(0, 0), now_);
    const auto to_grace = VWTravelRequestPacket::to_person(1, 0, grace.player());
    const auto next = desk_.answer(linus, to_grace, sessions_, land_, {may_enter_, may_visit_}, now_);
    ASSERT_EQ(next.result(), TravelResult::Granted) << "the place on that side is taken";
    EXPECT_GE(flat_distance(next.position(), grace.avatar().position()), 1.5F);
    EXPECT_GE(flat_distance(next.position(), answer.position()), 1.5F);
    EXPECT_LE(flat_distance(next.position(), grace.avatar().position()), 5.0F);
}

TEST_F(TravelDeskTest, FindsNobodyWhoCouldNotBeSeen) {
    const auto& far = sessions_.join(PeerId{2}, "Grace", from_spawn(5000, 0), now_);
    EXPECT_EQ(ask(VWTravelRequestPacket::to_person(1, 0, far.player())).result(),
              TravelResult::PersonNotHere);
    now_ += 1s;
    EXPECT_EQ(ask(VWTravelRequestPacket::to_person(1, 0, ada_.player())).result(),
              TravelResult::PersonNotHere) << "not to themselves";
}

TEST_F(TravelDeskTest, GoesAnyDistanceToSomeoneWhoLetsThem) {
    const auto flat = from_spawn(40'000, -70'000);
    const auto& grace = sessions_.join(PeerId{2}, "Grace", flat, now_);
    may_visit_ = [&](const PlayerSession& host) { return host.player() == grace.player(); };
    const auto answer = ask(VWTravelRequestPacket::to_person(1, 0, grace.player()));
    ASSERT_EQ(answer.result(), TravelResult::Granted);
    EXPECT_LE(flat_distance(answer.position(), flat), 10.0F);
}

TEST_F(TravelDeskTest, MovesAboutTheOldPlaceNoLongerCount) {
    const MoveValidator validator{rules_};
    ASSERT_EQ(ask(VWTravelRequestPacket::to_place(1, 50, from_spawn(20, 0))).result(),
              TravelResult::Granted);
    const wire::Move late{50, 0, from_spawn(0, 0), {}, 0};
    const wire::Move sneaky{51, 0, from_spawn(0, 0), {}, 0};
    const wire::Move next{51, 0, ada_.avatar().position(), {}, 0};
    EXPECT_FALSE(validator.budget_after(ada_, late, now_ + 1s));
    EXPECT_FALSE(validator.budget_after(ada_, sneaky, now_ + 30ms)) << "no travel saved up";
    EXPECT_TRUE(validator.budget_after(ada_, next, now_ + 30ms));
}

TEST_F(TravelDeskTest, RefusesPlacesThatAreNotOnThePlanet) {
    constexpr auto kLast = std::numeric_limits<std::int64_t>::max();
    constexpr auto kFirst = std::numeric_limits<std::int64_t>::min();
    for (const auto& place : {wire::WorldPosition{kLast, kLast, kLast}, wire::WorldPosition{0, 0, 0},
                              wire::WorldPosition{kFirst, kFirst, kFirst}}) {
        EXPECT_EQ(ask_for(place).result(), TravelResult::NowhereToStand);
        now_ += 10s;
    }
}

}  // namespace
}  // namespace vw::server
