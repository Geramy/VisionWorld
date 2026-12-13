#include "../Support/LandWorld.hpp"
#include "../Support/TestDatabase.hpp"

#include <VWLand/Office/ThingCommands.hpp>
#include <VWShared/Land/CityGrid.hpp>
#include <VWStorage/Tool/ThingList.hpp>

#include <string>
#include <vector>

namespace vw::storage {
namespace {

using namespace land;

using ThingListTest = TestDatabase;

TEST_F(ThingListTest, SaysWhatAPersonPutWhere) {
    make_tables();
    LandWorld world{address(), 0};
    world.enrol_everyone();
    const auto kPlace = CityGrid{}.at(-2, 7);
    world.claim(kAnn, kPlace);
    const things::ThingForm form{
        .shape = things::Shape::Ramp, .color = 0xFF'00'10, .size = {1'500, 20, 64'000}};
    const auto placed = world.ask(kAnn, &ThingCommands::place, kPlace, form,
                                  things::ThingPose{.place = things::ThingPlace::at({12, -3, 40})},
                                  3.0F);
    ASSERT_TRUE(placed);
    const auto id =
        std::to_string(static_cast<std::uint64_t>(placed->things.put.front().key()));

    Connection connection{address()};
    ThingList list{connection};
    EXPECT_EQ(list.lines_about(kAnn),
              (std::vector<std::string>{"1 things, for everyone to see",
                                        id + ": ramp #ff0010, 1.50 x 0.02 x 64.00 m, in City "
                                             "(-0.2852, -0.0815) at 12, 40, -3 m up"}));
    ASSERT_TRUE(world.operate(&OperatorCommands::hide_things, kAnn, true));
    EXPECT_EQ(list.lines_about(kAnn).front(), "1 things, hidden");
    EXPECT_EQ(list.lines_about(kBob), (std::vector<std::string>{"0 things, for everyone to see"}));
    EXPECT_EQ(list.lines_about(PersonId{9}).front(), "There is nobody with this number");
}

}  // namespace
}  // namespace vw::storage
