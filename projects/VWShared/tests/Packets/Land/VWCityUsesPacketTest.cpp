#include <VWShared/Packets/Land/VWCityUsesPacket.hpp>

#include <VWShared/Packets/Land/VWCityUsesQuestionPacket.hpp>

#include "../Core/RoundTrip.hpp"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <memory>

namespace vw::packets {
namespace {

using namespace land;

constexpr auto kLast = std::numeric_limits<std::int32_t>::max();
constexpr auto kFirst = std::numeric_limits<std::int32_t>::min();

TEST(VWCityUsesPacketTest, KeepsEveryCity) {
    auto uses = std::make_shared<CityUses>();
    uses->square = CitySquare::around({-3, 900});
    for (std::size_t i = 0; i < uses->uses.size(); ++i) {
        uses->uses[i] = CityUse{static_cast<std::uint8_t>(i % 4)};
    }
    const VWCityUsesPacket packet{7, uses};
    const auto parsed = round_trip(packet);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->request(), 7U);
    EXPECT_EQ(*parsed->uses(), *uses);
    EXPECT_LT(packet.to_frame().size(), 1'700U);
    expect_harmless(packet);
}

TEST(VWCityUsesPacketTest, RefusesWhatMakesNoSense) {
    const CityUses fine{.square = CitySquare::around({})};
    auto unknown = fine;
    unknown.uses.back() = CityUse{9};
    auto beyond = fine;
    beyond.square.corner.x = kLast;
    EXPECT_TRUE(round_trip(VWCityUsesPacket{1, std::make_shared<CityUses>(fine)}));
    EXPECT_FALSE(round_trip(VWCityUsesPacket{1, std::make_shared<CityUses>(unknown)}));
    EXPECT_FALSE(round_trip(VWCityUsesPacket{1, std::make_shared<CityUses>(beyond)}));
}

TEST(VWCityUsesPacketTest, AsksAboutASquareInTheWorld) {
    const auto square = CitySquare::around({5, -6});
    const auto parsed = round_trip(VWCityUsesQuestionPacket{7, square});
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->request(), 7U);
    EXPECT_EQ(parsed->square(), square);
    EXPECT_FALSE(round_trip(VWCityUsesQuestionPacket{7, {{.x = 0, .z = kLast}}}));
}

TEST(CitySquareTest, HasItsPlacesInOrder) {
    const auto square = CitySquare::around({5, -6});
    EXPECT_EQ(square.index_of(square.corner), 0U);
    for (const auto i : std::initializer_list<std::size_t>{0, 39, 40, 1'599}) {
        EXPECT_EQ(square.index_of(square.place_at(i)), i);
    }
    EXPECT_FALSE(square.index_of({square.corner.x - 1, square.corner.z}));
    EXPECT_FALSE(square.index_of({square.corner.x, square.corner.z + CitySquare::kPerSide}));
    EXPECT_FALSE(square.index_of({kLast, kFirst}));
}

TEST(CitySquareTest, StaysInTheWorldAtItsEdges) {
    for (const CityPlace place : {CityPlace{kFirst, kLast}, CityPlace{kLast, kFirst}}) {
        const auto square = CitySquare::around(place);
        EXPECT_TRUE(square.is_valid());
        EXPECT_TRUE(square.index_of(place));
    }
}

}  // namespace
}  // namespace vw::packets
