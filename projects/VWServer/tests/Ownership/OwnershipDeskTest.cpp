#include "LandTown.hpp"

#include <VWLand/Storage/DirectJournal.hpp>

namespace vw::server {
namespace {

using namespace land;

using OwnershipDeskTest = LandTown;

const CityPlace kPlace = kCities.at(3, 4);
const TileSet kCorner = TileSet::rectangle({0, 0}, 4, 4);

TEST_F(OwnershipDeskTest, LandGivenToAPersonAndAGroupIsStillTheirsAfterARestart) {
    ASSERT_TRUE(enter(kAnn));
    ASSERT_TRUE(enter(kBob));
    const auto city = claim(kAnn, kPlace);
    const auto bobs = AreaId{ask(kAnn, SplitArea{city, kCorner}).made()};
    const auto clubs = AreaId{ask(kAnn, SplitArea{city, TileSet::rectangle({10, 0}, 4, 4)}).made()};
    const auto club = GroupId{ask(kAnn, FoundGroup{"Club"}).made()};
    EXPECT_FALSE(ask(kAnn, GiveArea{bobs, person(kBob)}).refusal());
    EXPECT_FALSE(ask(kAnn, GiveArea{clubs, club}).refusal());
    EXPECT_FALSE(ask(kAnn, InvitePerson{club, person(kBob)}).refusal());
    EXPECT_FALSE(ask(kBob, JoinGroup{club}).refusal());
    EXPECT_FALSE(ask(kBob, GiveRight{bobs, Everyone{}, {}}).refusal());

    const auto expect_all = [&] {
        EXPECT_EQ(heard(kAnn).own_land.size(), 2U);
        EXPECT_EQ(heard(kBob).own_land.size(), 2U);
        EXPECT_EQ(heard(kBob).own_land.front().tiles, kCorner);
        EXPECT_EQ(heard(kBob).own_land.back().group, club);
        EXPECT_EQ(heard(kBob).own_groups.front().name, "Club");
        EXPECT_FALSE(desk_->may_enter(kAnn, ground_at(3, 4, 8, 8), ground_));
        EXPECT_TRUE(desk_->may_enter(kBob, ground_at(3, 4, 8, 8), ground_));
    };
    expect_all();
    open();
    ASSERT_TRUE(enter(kAnn));
    ASSERT_TRUE(enter(kBob));
    expect_all();
}

TEST_F(OwnershipDeskTest, NobodyOwnsLandWithoutSayingWhoTheyAre) {
    ASSERT_TRUE(enter(kAnn, std::nullopt, DeviceKey{1}));
    EXPECT_EQ(ask(kAnn, ClaimCity{kPlace, "City"}).refusal(), Refusal::NoSuchPerson);
    EXPECT_EQ(heard(kAnn).rights->actions(), ActionSet{Action::Enter});
}

TEST_F(OwnershipDeskTest, FreeCitiesAreCountedForTheHeadsetToo) {
    ASSERT_TRUE(enter(kAnn));
    claim(kAnn, kPlace);
    ASSERT_TRUE(enter(kBob, PersonKey{{2}}, DeviceKey{1}));
    EXPECT_EQ(ask(kBob, ClaimCity{kCities.at(7, 7), "Second"}).refusal(), Refusal::HasFreeCity);
}

TEST_F(OwnershipDeskTest, TheCityWithTheSpawnIsKeptForAll) {
    ASSERT_TRUE(enter(kAnn));
    EXPECT_EQ(ask(kAnn, ClaimCity{kCities.at(0, 0), "Mine"}).refusal(), Refusal::KeptForAll);
    EXPECT_FALSE(ask(kAnn, ClaimCity{kCities.at(0, 1), "Mine"}).refusal());
}

TEST_F(OwnershipDeskTest, AskingWithoutEndIsRefusedAlsoAfterComingBack) {
    rules_.requests_in_a_row = 3;
    open();
    ASSERT_TRUE(enter(kAnn));
    for (int i = 0; i < 3; ++i) {
        EXPECT_EQ(ask(kAnn, JoinGroup{GroupId{9}}).refusal(), Refusal::NoSuchGroup);
    }
    EXPECT_EQ(ask(kAnn, JoinGroup{GroupId{9}}).refusal(), Refusal::TooOften);
    desk_->left(kAnn);
    sessions_.leave(kAnn);
    ASSERT_TRUE(enter(kBob, PersonKey{{1}}, DeviceKey{1}));
    EXPECT_EQ(ask(kBob, JoinGroup{GroupId{9}}).refusal(), Refusal::TooOften);
    now_ += rules_.time_per_request;
    EXPECT_EQ(ask(kBob, JoinGroup{GroupId{9}}).refusal(), Refusal::NoSuchGroup);
}

TEST_F(OwnershipDeskTest, AnsweringSomeoneWhoLeftDoesNoHarm) {
    ASSERT_TRUE(enter(kAnn));
    const packets::VWLandRequestPacket claim{1, ClaimCity{kPlace, "City"}};
    EXPECT_FALSE(desk_->ask(kAnn, claim, now_));
    desk_->left(kAnn);
    sessions_.leave(kAnn);
    step();
    EXPECT_EQ(desk_->books().land.cities().size(), 1U);
}

TEST_F(OwnershipDeskTest, SuspendedPeopleStayOutWhateverTheySayTheyAre) {
    ASSERT_TRUE(enter(kAnn));
    const auto ann = person(kAnn);
    desk_.reset();
    {
        DirectJournal journal{*store_, 2};
        LandOffice office{journal, *store_->load(2), 2};
        ASSERT_TRUE(office.operate({}, &OperatorCommands::suspend, ann, std::optional{Term{}}));
        ASSERT_TRUE(office.settle().front().outcome);
    }
    open();
    EXPECT_EQ(enter(kAnn).refusal(), Refusal::Suspended);
    EXPECT_EQ(enter(kAnn, std::nullopt, DeviceKey{1}).refusal(), Refusal::Suspended);
    EXPECT_EQ(enter(kAnn, PersonKey{{77}}, DeviceKey{1}).refusal(), Refusal::Suspended);
    EXPECT_TRUE(enter(kAnn, PersonKey{{77}}, DeviceKey{77}));
}

}  // namespace
}  // namespace vw::server
