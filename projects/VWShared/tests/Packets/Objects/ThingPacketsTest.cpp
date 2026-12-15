#include <VWShared/Packets/Objects/VWThingRequestPacket.hpp>
#include <VWShared/Packets/Objects/VWThingsPacket.hpp>

#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>

#include "../Core/RoundTrip.hpp"

#include <limits>

namespace vw::packets {
namespace {

const land::CityGrid kCities;

using namespace things;

const land::CityPlace kCity = kCities.at(-30, 7);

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

ThingForm imported(std::uint8_t name) {
    ModelForm model{.bytes = 5'000, .triangles = 12, .made = {1'500, 0, 40'000}};
    model.file.fill(name);
    return {.size = model.scaled_to(8'000), .model = model};
}

TEST(VWThingRequestPacketTest, SaysWhatWasImported) {
    const auto thing = some_thing(1);
    for (const ThingRequest& deed : {ThingRequest{PlaceThing{kCity, imported(7), thing.pose}},
                                     ThingRequest{ChangeThing{thing.id, imported(7), thing.pose}}}) {
        const auto arrived = round_trip(VWThingRequestPacket{77, deed});
        ASSERT_TRUE(arrived);
        EXPECT_EQ(arrived->deed(), deed);
        expect_harmless(VWThingRequestPacket{77, deed});
    }
}

TEST(VWThingRequestPacketTest, CarriesValidHoldModesAndRejectsUnknownHold) {
    const auto thing = some_thing(2);
    for (const Hold hold : {Hold::Fixed, Hold::Loose, Hold::Phantom}) {
        for (const bool interactable : {false, true}) {
            for (const CollisionShape col : {CollisionShape::Auto, CollisionShape::Box, CollisionShape::Mesh}) {
                const ThingRequest place =
                    PlaceThing{kCity, thing.form, thing.pose, hold, interactable, col};
                const ThingRequest change =
                    ChangeThing{thing.id, thing.form, thing.pose, hold, interactable, col};
                EXPECT_EQ(round_trip(VWThingRequestPacket{10, place})->deed(), place);
                EXPECT_EQ(round_trip(VWThingRequestPacket{11, change})->deed(), change);
            }
        }
    }
    const ThingRequest bogus = ChangeThing{thing.id, thing.form, thing.pose, Hold{99}, false};
    EXPECT_FALSE(round_trip(VWThingRequestPacket{12, bogus}).has_value());

    // ThingWire packs interactable + collision shape into hold without changing wire layout.
    auto interactive = some_thing(3);
    interactive.hold = Hold::Loose;
    interactive.interactable = true;
    interactive.collision = CollisionShape::Box;
    const VWThingsPacket::News news{.square = {.city = kCity}, .things = {interactive}};
    const auto arrived = round_trip(VWThingsPacket{news});
    ASSERT_TRUE(arrived);
    ASSERT_EQ(arrived->news().things.size(), 1U);
    EXPECT_EQ(arrived->news().things[0].hold, Hold::Loose);
    EXPECT_TRUE(arrived->news().things[0].interactable);
    EXPECT_EQ(arrived->news().things[0].collision, CollisionShape::Box);
}

TEST(VWThingsPacketTest, NamesEachModelOnce) {
    VWThingsPacket::News news{.square = {.city = kCity}};
    for (std::uint64_t i = 0; i < 100; ++i) {
        news.things.push_back(some_thing(i + 1));
        news.things.back().form = imported(static_cast<std::uint8_t>(i % 2 + 1));
    }
    news.things.push_back(some_thing(101));
    EXPECT_LT(VWThingsPacket{news}.to_frame().size(), std::size_t{101 * 70 + 2 * 52 + 200});
    const auto arrived = round_trip(VWThingsPacket{news});
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->news(), news);
}

TEST(VWThingsPacketTest, KeepsThingsAndWhatIsGone) {
    const VWThingsPacket::News news{.square = {.city = kCity, .x = 7, .z = 6},
                                    .starts_over = true,
                                    .things = {some_thing(1), some_thing(2)},
                                    .gone = {ThingId{3}},
                                    .owners = {{PersonId{6}, "Zoë"}, {PersonId{7}, ""}}};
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
    for (std::uint64_t i = 0; i < VWThingsPacket::kMostOwners; ++i) {
        news.owners.emplace(PersonId{i}, std::string(64, 'x'));
    }
    EXPECT_LE(VWThingsPacket{news}.to_frame().size(), kMaxReliableFrameBytes);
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
