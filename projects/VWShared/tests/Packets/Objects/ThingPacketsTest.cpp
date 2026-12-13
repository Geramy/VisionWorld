#include <VWShared/Packets/Objects/VWThingRequestPacket.hpp>
#include <VWShared/Packets/Objects/VWThingsPacket.hpp>

#include <VWShared/Packets/Core/FrameLimits.hpp>

#include "../Core/RoundTrip.hpp"

#include <limits>

namespace vw::packets {
namespace {

using namespace things;

constexpr land::CityPlace kCity{.x = std::numeric_limits<std::int32_t>::min(), .z = 7};

Thing some_thing(std::uint64_t id) {
    return {.id = ThingId{id},
            .form = {.shape = Shape::Ramp,
                     .material = Material::Glass,
                     .color = 0x12'34'56,
                     .size = {10, 64'000, 1'234}},
            .pose = {.place = {.x = 1, .y = -2'000'000, .z = 67'108'863},
                     .turn = ThingTurn::of({0.5F, -0.5F, 0.5F, 0.5F})},
            .owner = PersonId{0xFFFF'0000'0000'0001}};
}

TEST(VWThingRequestPacketTest, KeepsWhatIsAskedFor) {
    const auto thing = some_thing(0xFEDC'BA98'7654'3210);
    for (const ThingRequest& deed :
         {ThingRequest{PlaceThing{.city = kCity, .form = thing.form, .pose = thing.pose}},
          ThingRequest{ChangeThing{.thing = thing.id, .form = thing.form, .pose = thing.pose}},
          ThingRequest{RemoveThing{.thing = thing.id}}}) {
        const VWThingRequestPacket packet{77, deed};
        const auto arrived = round_trip(packet);
        ASSERT_TRUE(arrived);
        EXPECT_EQ(arrived->request(), 77U);
        EXPECT_EQ(arrived->deed(), deed);
        expect_harmless(packet);
    }
}

TEST(VWThingRequestPacketTest, RejectsThingsThatCannotBe) {
    auto thing = some_thing(1);
    const auto arrives = [&] {
        return round_trip(VWThingRequestPacket{1, ChangeThing{thing.id, thing.form, thing.pose}})
            .has_value();
    };
    EXPECT_TRUE(arrives());
    thing.form.size.x = 0;
    EXPECT_FALSE(arrives());
    thing = some_thing(1);
    thing.form.shape = Shape{0};
    EXPECT_FALSE(arrives());
    thing = some_thing(1);
    thing.pose.place.x = -1;
    EXPECT_FALSE(arrives());
    thing = some_thing(1);
    thing.pose.turn.w = 0;
    EXPECT_FALSE(arrives());
}

TEST(VWThingsPacketTest, KeepsThingsAndWhatIsGone) {
    const VWThingsPacket::News news{.square = {.city = kCity, .x = 7, .z = 6},
                                    .starts_over = true,
                                    .things = {some_thing(1), some_thing(2)},
                                    .gone = {ThingId{3}}};
    const auto arrived = round_trip(VWThingsPacket{news});
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->news(), news);
    expect_harmless(VWThingsPacket{news});

    const VWThingsPacket::News nothing{.square = {.city = kCity}, .starts_over = true};
    EXPECT_EQ(round_trip(VWThingsPacket{nothing})->news(), nothing);
}

TEST(VWThingsPacketTest, TheLargestOneFits) {
    VWThingsPacket::News news{.square = {.city = kCity}};
    for (std::uint64_t i = 0; i < VWThingsPacket::kMostThings; ++i) {
        news.things.push_back(some_thing(i));
    }
    EXPECT_LE(VWThingsPacket{news}.to_frame().size(), kMaxReliableFrameBytes / 2);
}

TEST(ThingSquareTest, HasThingsByTheirMiddle) {
    const auto square = [](float x, float z) {
        return ThingSquare::containing(kCity, ThingPlace::at({x, 0.0F, z}));
    };
    EXPECT_EQ(square(127.9F, 128.0F), (ThingSquare{.city = kCity, .x = 0, .z = 1}));
    EXPECT_EQ(square(1'023.0F, 1'023.0F).index(), ThingSquare::kPerCity - 1);
    EXPECT_EQ(ThingSquare::from_index(kCity, square(300.0F, 700.0F).index()),
              square(300.0F, 700.0F));
}

}  // namespace
}  // namespace vw::packets
