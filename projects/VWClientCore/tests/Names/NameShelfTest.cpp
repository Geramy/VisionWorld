#include <VWClientCore/Names/NameShelf.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::client {
namespace {

TEST(NameShelfTest, DrawsEachNameOnce) {
    NameShelf shelf{2, 3};
    shelf.begin_frame();
    EXPECT_FALSE(shelf.find("Ada"));
    const auto ada = shelf.put("Ada");
    ASSERT_TRUE(ada);
    EXPECT_EQ(shelf.find("Ada"), ada);

    const auto grace = shelf.put("Grace");
    ASSERT_TRUE(grace);
    EXPECT_NE(grace, ada);
}

TEST(NameShelfTest, KeepsWhatTheGraphicsChipMayStillRead) {
    NameShelf shelf{2, 3};
    shelf.begin_frame();
    const auto ada = shelf.put("Ada");
    static_cast<void>(shelf.put("Grace"));
    for (int frame = 0; frame < 3; ++frame) {
        shelf.begin_frame();
        EXPECT_TRUE(shelf.find("Grace"));
        EXPECT_FALSE(shelf.put("Alan"));
    }

    shelf.begin_frame();
    EXPECT_EQ(shelf.put("Alan"), ada);
    EXPECT_FALSE(shelf.find("Ada"));
    EXPECT_TRUE(shelf.find("Grace"));
}

TEST(NameShelfTest, MakesRoomForTheTextsThatThereAre) {
    constexpr std::size_t kMost = 100;
    std::size_t room = 0;
    int steps = 0;
    for (std::size_t place = 0; place < kMost; ++place) {
        if (place >= room) {
            room = NameShelf::room_for(place, kMost);
            ++steps;
        }
        EXPECT_GT(room, place);
        EXPECT_LE(room, kMost);
        EXPECT_LE(room, std::max<std::size_t>(2 * place, 8));
    }
    EXPECT_LE(steps, 5);
    EXPECT_EQ(NameShelf::room_for(0, 3), 3U);
}

}  // namespace
}  // namespace vw::client
