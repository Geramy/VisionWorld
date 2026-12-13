#include "LandTown.hpp"

namespace vw::server {
namespace {

using namespace land;

/// What owners do with land they hold, beside splitting and giving.
class OwnersRowsTest : public LandTown {
protected:
    static inline const CityPlace kPlace = kCities.at(3, 4);
    static constexpr std::chrono::seconds kAMoment{2};

    void SetUp() override {
        LandTown::SetUp();
        ASSERT_TRUE(enter(kAnn));
        ASSERT_TRUE(enter(kBob));
        city_ = claim(kAnn, kPlace);
        parcel_ = AreaId{ask(kAnn, SplitArea{city_, TileSet::rectangle({0, 0}, 4, 4)}).made()};
        ASSERT_FALSE(ask(kAnn, GiveArea{parcel_, person(kBob)}).refusal());
    }

    packets::VWLandAccessPacket access(PeerId peer, AreaId area) {
        now_ += std::chrono::seconds{1};
        return *desk_->ask(peer, packets::VWLandAccessQuestionPacket{9, area}, now_);
    }

    AreaId city_{};
    AreaId parcel_{};
};

TEST_F(OwnersRowsTest, LettingGoTakesTwoDeliberateAsks) {
    const LetGo let_go{parcel_};
    EXPECT_EQ(ask(kAnn, let_go).refusal(), Refusal::NotYours);
    EXPECT_EQ(ask(kBob, let_go).refusal(), Refusal::AskedOnce);
    EXPECT_EQ(ask(kBob, let_go).refusal(), Refusal::AskedOnce) << "a double tap";
    now_ += kAMoment;
    EXPECT_EQ(ask(kBob, let_go).refusal(), std::nullopt);
    EXPECT_TRUE(heard(kBob).own_land.empty());
    EXPECT_EQ(ask(kBob, let_go).refusal(), Refusal::NoSuchArea);
    EXPECT_TRUE(heard(kAnn).own_land.front().is_whole_city());
}

TEST_F(OwnersRowsTest, TheFirstAskIsForgotten) {
    ASSERT_EQ(ask(kBob, LetGo{parcel_}).refusal(), Refusal::AskedOnce);
    now_ += SecondAsk::kLatest + kAMoment;
    EXPECT_EQ(ask(kBob, LetGo{parcel_}).refusal(), Refusal::AskedOnce) << "too long ago";
    now_ += kAMoment;
    ASSERT_FALSE(ask(kBob, SetRoad{parcel_, true}).refusal());
    EXPECT_EQ(ask(kBob, LetGo{parcel_}).refusal(), Refusal::AskedOnce) << "it is another land now";
}

TEST_F(OwnersRowsTest, EveryoneNearReadsTheNewName) {
    stand(kBob, ground_at(3, 4, 500, 500));
    ASSERT_FALSE(ask(kAnn, RenameCity{city_, "New"}).refusal());
    step(std::chrono::seconds{2});
    EXPECT_EQ(heard(kBob).cities.at(kPlace)->name, "New");
    EXPECT_EQ(ask(kBob, RenameCity{city_, "Bob's"}).refusal(), Refusal::NotYours);
    open();
    EXPECT_EQ(desk_->books().land.cities().find(city_)->name, "New");
}

TEST_F(OwnersRowsTest, OnlyManagersReadTheRights) {
    const auto club = GroupId{ask(kAnn, FoundGroup{"Club"}).made()};
    const Grant build{{Action::Build}, {}};
    const Term ended{Time{std::chrono::seconds{1}}};
    ASSERT_FALSE(ask(kAnn, GiveRight{city_, GroupMembers{club, std::nullopt}, build}).refusal());
    ASSERT_FALSE(ask(kAnn, GiveRight{city_, Neighbours{city_}, build}).refusal());
    ASSERT_FALSE(ask(kAnn, BanPerson{city_, person(kBob), {}}).refusal());
    ASSERT_FALSE(ask(kBob, BanPerson{parcel_, person(kAnn), ended}).refusal());

    const auto list = access(kAnn, city_);
    ASSERT_EQ(list.refusal(), std::nullopt);
    EXPECT_EQ(list.access().area, city_);
    EXPECT_EQ(list.access().given,
              (std::vector<LandAccess::Given>{
                  {GroupMembers{club, std::nullopt}, build, "Club"},
                  {Neighbours{city_}, build, "City"},
                  {Everyone{}, {{Action::Enter}, {}}, ""}}));
    EXPECT_EQ(list.access().bans, (std::vector<LandAccess::Ban>{{person(kBob), {}, "Peer"}}));

    EXPECT_EQ(access(kBob, city_).refusal(), Refusal::NotYours);
    EXPECT_EQ(access(kBob, city_).access(), LandAccess{});
    EXPECT_TRUE(access(kBob, parcel_).access().bans.empty()) << "that ban has ended";
    EXPECT_EQ(access(kBob, AreaId{99}).refusal(), Refusal::NoSuchArea);

    ASSERT_FALSE(ask(kAnn, UnbanPerson{city_, person(kBob)}).refusal());
    ASSERT_FALSE(
        ask(kAnn, GiveRight{city_, person(kBob), {{Action::Enter, Action::Manage}, {}}}).refusal());
    EXPECT_EQ(access(kBob, city_).refusal(), std::nullopt) << "a manager";
}

TEST_F(OwnersRowsTest, ThoseWhoAskTooOftenHearIt) {
    for (std::size_t i = 0; i < rules_.questions_in_a_row; ++i) {
        static_cast<void>(desk_->ask(kAnn, packets::VWLandAccessQuestionPacket{9, city_}, now_));
    }
    EXPECT_EQ(desk_->ask(kAnn, packets::VWLandAccessQuestionPacket{9, city_}, now_)->refusal(),
              Refusal::TooOften);
}

TEST_F(OwnersRowsTest, FactsSayWhatCanBeRenamedAndLetGo) {
    constexpr auto kTile = static_cast<float>(Tile::kSizeMetres);
    const auto options = [&](PeerId peer, const Tile& tile) {
        now_ += std::chrono::seconds{1};
        return desk_->ask(peer, 
                          packets::VWLandQuestionPacket{1, things::CityFrame{kPlace}.on_ground(
                                                               (static_cast<float>(tile.x) + 0.5F) * kTile,
                                                               (static_cast<float>(tile.z) + 0.5F) * kTile)},
                          now_)
            ->facts()
            .options;
    };
    EXPECT_TRUE(options(kAnn, {30, 30}).contains(LandOption::Rename));
    EXPECT_TRUE(options(kAnn, {30, 30}).contains(LandOption::LetGo));
    EXPECT_FALSE(options(kBob, {1, 1}).contains(LandOption::Rename));
    EXPECT_TRUE(options(kBob, {1, 1}).contains(LandOption::LetGo));
    EXPECT_TRUE(options(kAnn, {1, 1}).empty());
}

}  // namespace
}  // namespace vw::server
