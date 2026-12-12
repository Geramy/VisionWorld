#include <VWShared/Packets/Land/VWLandAccessPacket.hpp>

#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Packets/Land/VWLandAccessQuestionPacket.hpp>

#include "../Core/RoundTrip.hpp"

#include <string>

namespace vw::packets {
namespace {

using namespace land;

const Term kLater{Time{std::chrono::seconds{1'800'000'000}}};

TEST(VWLandAccessPacketTest, KeepsWhoMayDoWhat) {
    const LandAccess access{
        .area = AreaId{9},
        .given = {{PersonId{3}, {{Action::Build}, kLater}, "Bob"},
                  {GroupMembers{GroupId{4}, RoleId::Head}, {ActionSet::all(), {}}, "Club"},
                  {Everyone{}, {{Action::Enter}, {}}, ""}},
        .bans = {{PersonId{5}, kLater, "Cat"}, {PersonId{6}, {}, ""}}};
    const auto parsed = round_trip(VWLandAccessPacket{7, access});
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->request(), 7U);
    EXPECT_EQ(parsed->refusal(), std::nullopt);
    EXPECT_EQ(parsed->access(), access);
    expect_harmless(VWLandAccessPacket{7, access});
}

TEST(VWLandAccessPacketTest, SaysWhyThereIsNoList) {
    const auto parsed = round_trip(VWLandAccessPacket{7, Refusal::NotYours});
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->refusal(), Refusal::NotYours);
    EXPECT_EQ(parsed->access(), LandAccess{});
}

TEST(VWLandAccessPacketTest, TheLongestListFits) {
    LandAccess access;
    for (std::size_t i = 0; i < LandAccess::kMaxEntries; ++i) {
        access.given.push_back({PersonId{i}, {ActionSet::all(), kLater}, std::string(64, 'x')});
    }
    EXPECT_LE((VWLandAccessPacket{1, access}.to_frame().size()), kMaxReliableFrameBytes);
    EXPECT_EQ(round_trip(VWLandAccessPacket{1, access})->access(), access);
    access.bans.push_back({PersonId{1}, {}, ""});
    EXPECT_FALSE(round_trip(VWLandAccessPacket{1, access}));
}

TEST(VWLandAccessPacketTest, AsksAboutOneArea) {
    const auto parsed = round_trip(VWLandAccessQuestionPacket{7, AreaId{8}});
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->request(), 7U);
    EXPECT_EQ(parsed->area(), AreaId{8});
}

}  // namespace
}  // namespace vw::packets
