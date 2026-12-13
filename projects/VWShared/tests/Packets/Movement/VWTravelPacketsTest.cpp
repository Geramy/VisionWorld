#include <VWShared/Packets/Movement/VWTravelAnswerPacket.hpp>
#include <VWShared/Packets/Movement/VWTravelRequestPacket.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/CityGrid.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace vw::packets {
namespace {

const land::CityGrid kCities;

const wire::WorldPosition kPlace = kCities.place(-3, 7, {10.5F, 2.0F, 1000.0F});

template <typename Packet>
std::optional<Packet> round_trip(const Packet& packet) {
    const auto frame = packet.to_frame();
    return Packet::parse(ByteView{frame}.subspan(1));
}

TEST(VWTravelPacketsTest, AsksForAPlaceOrAPerson) {
    const auto place = round_trip(VWTravelRequestPacket::to_place(5, 70, kPlace));
    ASSERT_TRUE(place);
    EXPECT_FALSE(place->person());
    EXPECT_EQ(place->request(), 5U);
    EXPECT_EQ(place->last_sequence(), 70U);
    EXPECT_EQ(place->place(), kPlace);

    const auto person = round_trip(VWTravelRequestPacket::to_person(6, 71, PlayerId{9}));
    ASSERT_TRUE(person);
    EXPECT_EQ(person->person(), PlayerId{9});
}

TEST(VWTravelPacketsTest, AnswersWithAPlaceOrAReason) {
    const auto yes = round_trip(VWTravelAnswerPacket{5, TravelResult::Granted, kPlace});
    ASSERT_TRUE(yes);
    EXPECT_EQ(yes->request(), 5U);
    EXPECT_EQ(yes->result(), TravelResult::Granted);
    EXPECT_EQ(yes->position(), kPlace);
    EXPECT_EQ(round_trip(VWTravelAnswerPacket{6, TravelResult::PersonNotHere, kPlace})->result(),
              TravelResult::PersonNotHere);
}

TEST(VWTravelPacketsTest, RejectsImpossibleValues) {
    const wire::WorldPosition nowhere{std::numeric_limits<std::int64_t>::max(), 0, 0};
    EXPECT_FALSE(round_trip(VWTravelRequestPacket::to_place(1, 1, nowhere)));
    EXPECT_FALSE(round_trip(VWTravelAnswerPacket{1, TravelResult{200}, kPlace}));
    const auto frame = VWTravelRequestPacket::to_place(1, 1, kPlace).to_frame();
    EXPECT_FALSE(VWTravelRequestPacket::parse(ByteView{frame}.subspan(1, frame.size() - 2)));
}

}  // namespace
}  // namespace vw::packets
