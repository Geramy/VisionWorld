#include <VWClientCore/Friends/FriendWords.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(FriendWordsTest, SaysNoMoreThanTheFriendAllows) {
    land::FriendPresence presence;
    EXPECT_EQ(FriendWords::about(presence), "Not here now");
    presence.is_online = true;
    EXPECT_EQ(FriendWords::about(presence), "In the world");
    presence.city = kCities.at(3, 4);
    EXPECT_EQ(FriendWords::about(presence), "In the open country");
    presence.city_name = "Ulm";
    EXPECT_EQ(FriendWords::about(presence), "In Ulm");
}

TEST(FriendWordsTest, HasASentenceForEveryRefusal) {
    for (int number = 0; number <= static_cast<int>(land::Refusal::BadContent); ++number) {
        EXPECT_TRUE(FriendWords::about(static_cast<land::Refusal>(number)).ends_with('.'));
    }
}

}  // namespace
}  // namespace vw::client
