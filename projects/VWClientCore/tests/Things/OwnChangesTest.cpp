#include <VWClientCore/Things/OwnChanges.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using things::Thing;

const land::CityPlace kCity = kCities.at(1, 2);
const things::ThingSquare kSquare{.city = kCity, .x = 0, .z = 0};

Thing thing(std::uint64_t id, std::uint32_t color) {
    return {.id = ThingId{id}, .form = {.color = color}};
}

class OwnChangesTest : public testing::Test {
protected:
    void server_shows(std::vector<Thing> things) {
        known = {};
        known(packets::VWThingsPacket{
            {.square = kSquare, .starts_over = true, .things = std::move(things)}});
    }
    /// The colours that the player sees.
    std::vector<std::uint32_t> seen(const std::optional<CityThing>& held = {}) {
        changes.update(known.squares(), 0.1F);
        std::vector<std::uint32_t> colors;
        changes.over(known.squares(), held).for_each([&](const auto&, const Thing& one) {
            colors.push_back(one.form.color);
        });
        return colors;
    }

    using Colors = std::vector<std::uint32_t>;
    KnownThings known;
    OwnChanges changes;
};

TEST_F(OwnChangesTest, AreSeenAtOnceAndOnlyOnce) {
    server_shows({thing(1, 10), thing(2, 20)});
    changes.add(7, {.before = thing(1, 10), .after = thing(1, 11), .city = kCity});
    EXPECT_EQ(seen(), (Colors{20, 11}));
    changes.add(8, {.before = thing(1, 11), .after = thing(1, 12), .city = kCity});
    EXPECT_EQ(seen(), (Colors{20, 12}));
    EXPECT_EQ(seen(CityThing{kCity, thing(1, 13)}), (Colors{20, 13}));

    EXPECT_TRUE(changes.hear(7, true, {}));
    EXPECT_TRUE(changes.hear(8, true, {}));
    EXPECT_EQ(seen(), (Colors{20, 12})) << "the server has not told everyone yet";
    server_shows({thing(1, 12), thing(2, 20)});
    EXPECT_EQ(seen(), (Colors{12, 20}));
}

TEST_F(OwnChangesTest, AreTakenBackWhenTheServerRefuses) {
    server_shows({thing(1, 10)});
    changes.add(1, {.before = thing(1, 10), .city = kCity});
    EXPECT_EQ(seen(), Colors{});
    EXPECT_TRUE(changes.hear(1, false, {}));
    EXPECT_EQ(seen(), Colors{10});
    EXPECT_FALSE(changes.hear(1, false, {})) << "nobody waits for it any more";
}

TEST_F(OwnChangesTest, ANewThingGetsItsIdFromTheServer) {
    changes.add(1, {.after = thing(0, 5), .city = kCity});
    EXPECT_EQ(seen(), Colors{5});
    changes.hear(1, true, ThingId{9});
    EXPECT_EQ(seen(), Colors{5});
    server_shows({thing(9, 5)});
    EXPECT_EQ(seen(), Colors{5});
    EXPECT_TRUE(changes.empty());
}

TEST_F(OwnChangesTest, NothingWaitsForEver) {
    changes.add(1, {.after = thing(0, 5), .city = kCity});
    changes.update(known.squares(), 61.0F);
    EXPECT_TRUE(changes.empty());
}

TEST_F(OwnChangesTest, TellTheServerWhatIsWanted) {
    const OwnChanges::Change placed{.after = thing(0, 5), .city = kCity};
    EXPECT_EQ(placed.request(), things::ThingRequest(things::PlaceThing{
                                    .city = kCity, .form = placed.after->form, .pose = {}}));
    const OwnChanges::Change removed{.before = thing(4, 5), .city = kCity};
    EXPECT_EQ(removed.request(), things::ThingRequest(things::RemoveThing{ThingId{4}}));
    const OwnChanges::Change painted{
        .before = thing(4, 5), .after = thing(4, 6), .city = kCity};
    EXPECT_EQ(painted.request(), things::ThingRequest(things::ChangeThing{
                                     ThingId{4}, painted.after->form, things::ThingPose{}}));
}

}  // namespace
}  // namespace vw::client
