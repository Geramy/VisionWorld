#include "OfficeFixture.hpp"

namespace vw::land {
namespace {

class LandOfficeTest : public OfficeFixture {
protected:
    void SetUp() override {
        OfficeFixture::SetUp();
        city_ = claim(kAnn);
        parcel_ = split(kAnn, city_, TileSet::rectangle({0, 0}, 4, 4));
    }

    AreaId city_{};
    AreaId parcel_{};
};

constexpr Grant kBuild{{Action::Build}, {}};

TEST_F(LandOfficeTest, OfTwoClaimsInOneTickTheFirstWins) {
    const CityPlace place{-5, -5};
    EXPECT_EQ(run(kBob, &AreaCommands::claim, place, "Bob's"), std::nullopt);
    EXPECT_EQ(run(kCat, &AreaCommands::claim, place, "Cat's"), Refusal::Taken);
    EXPECT_EQ(office_.books().land.owned_by(kCat).size(), 0U);
    EXPECT_EQ(store_.log().back().by, kBob) << "a refusal is not stored";
}

TEST_F(LandOfficeTest, ANewOwnerStartsWithoutOldRights) {
    ASSERT_EQ(run(kAnn, &AreaCommands::give, parcel_, kCat, kBuild), std::nullopt);
    ASSERT_EQ(run(kAnn, &AreaCommands::give, parcel_, Everyone{}, Grant{}), std::nullopt);
    ASSERT_TRUE(may(kCat, Action::Build, parcel_));
    ASSERT_FALSE(may(kBob, Action::Enter, parcel_));

    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, kBob), std::nullopt);
    EXPECT_FALSE(may(kCat, Action::Build, parcel_));
    EXPECT_FALSE(may(kAnn, Action::Build, parcel_));
    EXPECT_TRUE(may(kBob, Action::Build, parcel_));
    EXPECT_TRUE(may(kCat, Action::Enter, parcel_)) << "new land is open to visitors";
}

TEST_F(LandOfficeTest, ACutOffParcelKeepsItsRights) {
    ASSERT_EQ(run(kAnn, &AreaCommands::give, parcel_, Everyone{}, Grant{}), std::nullopt);
    ASSERT_EQ(run(kAnn, &AreaCommands::give, parcel_, kCat, kBuild), std::nullopt);
    const auto half = split(kAnn, parcel_, TileSet::rectangle({0, 0}, 2, 4));
    EXPECT_FALSE(may(kBob, Action::Enter, half)) << "private land does not open by cutting it";
    EXPECT_TRUE(may(kCat, Action::Build, half));
}

TEST_F(LandOfficeTest, MergedLandAllowsOnlyWhatBothDid) {
    const auto other = split(kAnn, city_, TileSet::rectangle({4, 0}, 4, 4));
    ASSERT_EQ(run(kAnn, &AreaCommands::give, parcel_, kCat, kBuild), std::nullopt);
    ASSERT_EQ(run(kAnn, &AreaCommands::ban, other, kBob, Term{}), std::nullopt);
    ASSERT_EQ(run(kAnn, &AreaCommands::merge, parcel_, other), std::nullopt);
    EXPECT_FALSE(may(kCat, Action::Build, parcel_));
    EXPECT_TRUE(may(kCat, Action::Enter, parcel_));
    EXPECT_FALSE(may(kBob, Action::Enter, parcel_));
    EXPECT_FALSE(office_.books().access.lists().contains(other));
}

TEST_F(LandOfficeTest, OnlyHeadsActForAGroup) {
    const auto club = found_group(kAnn);
    ASSERT_EQ(run(kAnn, &PeopleCommands::invite, club, kBob), std::nullopt);
    ASSERT_EQ(run(kBob, &PeopleCommands::join, club), std::nullopt);
    EXPECT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, GroupId{99}), Refusal::NoSuchGroup);
    EXPECT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, PersonId{99}), Refusal::NoSuchPerson);
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, club), std::nullopt);

    EXPECT_EQ(run(kBob, &AreaCommands::transfer, parcel_, kBob), Refusal::NotYours);
    EXPECT_EQ(run(kAnn, &PeopleCommands::dissolve, club), Refusal::StillOwnsLand);
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, kAnn), std::nullopt);
    EXPECT_EQ(run(kAnn, &PeopleCommands::dissolve, club), std::nullopt);
}

TEST_F(LandOfficeTest, TheRightToTransferDoesNotGiveLandAway) {
    ASSERT_EQ(run(kAnn, &AreaCommands::give, parcel_, kBob, Grant{ActionSet::all(), {}}),
              std::nullopt);
    EXPECT_TRUE(may(kBob, Action::Transfer, parcel_));
    EXPECT_EQ(run(kBob, &AreaCommands::transfer, parcel_, kBob), Refusal::NotYours);
    EXPECT_EQ(run(kBob, &AreaCommands::split, parcel_, TileSet::rectangle({0, 0}, 2, 4)),
              Refusal::NotYours);
    EXPECT_EQ(run(kBob, &AreaCommands::offer, parcel_, Offer{.credits = 1, .buyer = {}}),
              Refusal::NotYours);
}

TEST_F(LandOfficeTest, ACityThatChangesHandsLeavesItsState) {
    const auto state = ask(kAnn, &RegionCommands::found, city_, "State");
    ASSERT_TRUE(state);
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, kCat), std::nullopt);
    EXPECT_NE(office_.books().regions.region_of(city_), nullptr) << "it was only a parcel";
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, city_, kBob), std::nullopt);
    EXPECT_EQ(office_.books().regions.region_of(city_), nullptr);
    EXPECT_TRUE(area(parcel_)->is_owned_by(kCat));
}

TEST_F(LandOfficeTest, ADeviceIsFoundAgainAsTheSamePerson) {
    DeviceKey first{};
    first.back() = 1;
    DeviceKey second{};
    second.back() = 2;
    ASSERT_TRUE(operate(&OperatorCommands::admit, first));
    const auto person = office_.books().people.person_with(first);
    ASSERT_TRUE(person);
    EXPECT_FALSE(operate(&OperatorCommands::admit, first)) << "they are here already";
    EXPECT_EQ(office_.books().people.person_with(second), std::nullopt);

    ASSERT_TRUE(operate(&OperatorCommands::link, second, *person));
    EXPECT_EQ(office_.books().people.person_with(second), person);
    EXPECT_EQ(operate(&OperatorCommands::link, second, kAnn).refusal(), Refusal::Taken);
    ASSERT_TRUE(operate(&OperatorCommands::unlink, first));
    EXPECT_EQ(operate(&OperatorCommands::unlink, first).refusal(), Refusal::NoSuchDevice);
    EXPECT_TRUE(office_.books().people.exists(*person));

    ASSERT_TRUE(operate(&OperatorCommands::remove, *person));
    EXPECT_EQ(office_.books().people.devices().size(), 0U);
}

TEST_F(LandOfficeTest, APersonHasFewDevices) {
    DeviceKey device{};
    for (std::size_t i = 0; i < Device::kMaxPerPerson; ++i) {
        ++device.front();
        ASSERT_TRUE(operate(&OperatorCommands::link, device, kAnn));
    }
    ++device.front();
    EXPECT_EQ(operate(&OperatorCommands::link, device, kAnn).refusal(), Refusal::TooMany);
}

TEST_F(LandOfficeTest, SuspendedPeopleAskForNothing) {
    ASSERT_TRUE(operate(&OperatorCommands::suspend, kAnn, Term{}));
    EXPECT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, kBob), Refusal::Suspended);
    EXPECT_EQ(run(PersonId{99}, &AreaCommands::claim, CityPlace{1, 1}, "X"), Refusal::NoSuchPerson);
    ASSERT_TRUE(operate(&OperatorCommands::suspend, kAnn, std::nullopt));
    EXPECT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, kBob), std::nullopt);
}

}  // namespace
}  // namespace vw::land
