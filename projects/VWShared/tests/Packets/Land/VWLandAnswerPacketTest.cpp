#include <VWShared/Packets/Land/VWLandAnswerPacket.hpp>

#include <VWShared/Packets/Land/VWEntryRefusedPacket.hpp>
#include <VWShared/Packets/Land/VWLandRightsPacket.hpp>

#include "../Core/RoundTrip.hpp"

namespace vw::packets {
namespace {

TEST(VWLandAnswerPacketTest, SaysWhatWasMadeOrWhyNot) {
    const auto done = round_trip(VWLandAnswerPacket::done(4, 99));
    ASSERT_TRUE(done);
    EXPECT_EQ(done->request(), 4U);
    EXPECT_EQ(done->refusal(), std::nullopt);
    EXPECT_EQ(done->made(), 99U);

    for (const auto why : {land::Refusal::NoSuchArea, land::Refusal::YouBlocked}) {
        const auto refused = round_trip(VWLandAnswerPacket::refused(5, why));
        ASSERT_TRUE(refused);
        EXPECT_EQ(refused->refusal(), why);
    }
}

TEST(VWLandAnswerPacketTest, RejectsAReasonThatDoesNotExist) {
    const auto last = static_cast<std::uint8_t>(land::Refusal::YouBlocked);
    EXPECT_FALSE(round_trip(VWLandAnswerPacket::refused(5, land::Refusal{std::uint8_t(last + 1)})));
    expect_harmless(VWLandAnswerPacket::done(4, 99));
}

TEST(VWLandRightsPacketTest, TellsWhatIsAllowedWhere) {
    const VWLandRightsPacket rights{AreaId{6}, {land::Action::Enter, land::Action::Manage}};
    EXPECT_EQ(round_trip(rights), rights);
    const VWLandRightsPacket unclaimed{std::nullopt, {land::Action::Enter}};
    EXPECT_EQ(round_trip(unclaimed), unclaimed);
    EXPECT_EQ(round_trip(VWEntryRefusedPacket{AreaId{6}})->area(), AreaId{6});
}

}  // namespace
}  // namespace vw::packets
