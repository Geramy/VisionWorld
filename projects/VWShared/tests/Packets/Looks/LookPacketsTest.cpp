#include "../Core/RoundTrip.hpp"

#include <VWShared/Packets/Looks/VWLookRequestPacket.hpp>
#include <VWShared/Packets/Looks/VWPlayerLookPacket.hpp>

namespace vw::packets {
namespace {

avatar::AvatarLook changed_look() {
    avatar::AvatarLook look;
    EXPECT_TRUE(look.set_person("ada"));
    look.set_slider(avatar::Skeleton::kSliders.id_at(0), 0.5F);
    look.wear(avatar::Skeleton::kSlots.id_at(0), {{}, 0x8D5524});
    return look;
}

TEST(LookPacketsTest, ARequestArrivesAsItWas) {
    const VWLookRequestPacket packet{7, {changed_look()}};
    const auto arrived = round_trip(packet);
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->request(), 7U);
    EXPECT_EQ(arrived->deed().look, changed_look());
    expect_harmless(packet);
}

TEST(LookPacketsTest, TheLookOfAPlayerArrivesAsItWas) {
    const VWPlayerLookPacket packet{PlayerId{3},
                                    std::make_shared<const avatar::AvatarLook>(changed_look())};
    const auto arrived = round_trip(packet);
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->player(), PlayerId{3});
    ASSERT_NE(arrived->look(), nullptr);
    EXPECT_EQ(*arrived->look(), changed_look());
    expect_harmless(packet);

    const auto nothing = round_trip(VWPlayerLookPacket{PlayerId{4}, nullptr});
    ASSERT_TRUE(nothing);
    EXPECT_EQ(nothing->look(), nullptr);
}

}  // namespace
}  // namespace vw::packets
