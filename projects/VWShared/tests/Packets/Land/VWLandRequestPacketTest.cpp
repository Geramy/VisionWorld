#include <VWShared/Packets/Land/VWLandRequestPacket.hpp>

#include <VWShared/Land/CityGrid.hpp>

#include "../Core/RoundTrip.hpp"

#include <limits>
#include <string>

namespace vw::packets {
namespace {

const land::CityGrid kCities;

using namespace land;

const Term kLater{Time{std::chrono::seconds{1'800'000'000}}};

void expect_kept(const LandRequest& deed) {
    const auto parsed = round_trip(VWLandRequestPacket{77, deed});
    ASSERT_TRUE(parsed) << deed.index();
    EXPECT_EQ(parsed->request(), 77U);
    EXPECT_EQ(parsed->deed(), deed) << deed.index();
}

TEST(VWLandRequestPacketTest, KeepsEveryDeed) {
    const AreaId area{std::numeric_limits<std::uint64_t>::max()};
    expect_kept(ClaimCity{.place = kCities.at(-3, 9), .name = "B\xC3\xBCro"});
    expect_kept(SplitArea{.area = area, .piece = TileSet::rectangle({5, 60}, 3, 4)});
    expect_kept(MergeAreas{.area = area, .other = AreaId{2}});
    expect_kept(GiveArea{.area = area, .to = PersonId{4}});
    expect_kept(GiveArea{.area = area, .to = GroupId{4}});
    expect_kept(SetRoad{.area = area, .is_road = true});
    expect_kept(BanPerson{.area = area, .person = PersonId{8}, .term = kLater});
    expect_kept(BanPerson{.area = area, .person = PersonId{8}, .term = {}});
    expect_kept(UnbanPerson{.area = area, .person = PersonId{8}});
    expect_kept(RenameCity{.area = area, .name = "B\xC3\xBCro"});
    expect_kept(LetGo{.area = area});
}

TEST(VWLandRequestPacketTest, RejectsCitiesThatAreNoSquareOnTheGround) {
    const auto place = kCities.at(-3, 9);
    const auto arrives = [](const CityPlace& claimed) {
        return round_trip(VWLandRequestPacket{1, ClaimCity{.place = claimed, .name = "City"}}).has_value();
    };
    EXPECT_TRUE(arrives(place));
    EXPECT_FALSE(arrives({}));
    auto high = place;
    high.middle = globe::Place::above(place.middle.up(), 20.0);
    EXPECT_FALSE(arrives(high));
    auto upright = place;
    upright.ahead = CityPlace::Heading::at(place.middle.up());
    EXPECT_FALSE(arrives(upright));
    auto turnless = place;
    turnless.ahead = {};
    EXPECT_FALSE(arrives(turnless));
}

TEST(VWLandRequestPacketTest, GivesRightsToAnyone) {
    const Grant grant{.actions = {Action::Enter, Action::Build}, .term = kLater};
    for (const auto& to : {Subject{PersonId{3}}, Subject{GroupMembers{GroupId{3}, std::nullopt}},
                           Subject{GroupMembers{GroupId{3}, RoleId{7}}}, Subject{OwnersFriends{}},
                           Subject{Neighbours{AreaId{3}}}, Subject{Everyone{}}}) {
        expect_kept(GiveRight{.area = AreaId{1}, .to = to, .grant = grant});
    }
}

TEST(VWLandRequestPacketTest, SurvivesBrokenBytes) {
    expect_harmless(VWLandRequestPacket{1, ClaimCity{.place = kCities.at(1, 2), .name = "City"}});
    expect_harmless(VWLandRequestPacket{
        1, GiveRight{.area = AreaId{1}, .to = Everyone{}, .grant = {.actions = {}, .term = {}}}});
}

}  // namespace
}  // namespace vw::packets
