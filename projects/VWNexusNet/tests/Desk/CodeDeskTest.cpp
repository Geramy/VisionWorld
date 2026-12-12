#include <VWNexusNet/Desk/CodeDesk.hpp>

#include <VWSchemas/nexus/WorldCode_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

constexpr CodePlaces::TimePoint kNow{};

std::optional<std::string> a_code() {
    return "12345678";
}

TEST(CodeDeskTest, HandsOutACode) {
    CodeDesk desk{a_code, {}};
    const auto answer = desk.ask("someone", kNow);
    ASSERT_TRUE(answer);
    EXPECT_EQ(answer->status, 200);
    const auto code = packets::TablePayload<wire::WorldCode>::parse(answer->body);
    ASSERT_TRUE(code);
    EXPECT_EQ(code->table().invite()->str(), "12345678");
}

TEST(CodeDeskTest, SaysWhoHasToComeBackAndWhoHasToWait) {
    CodeDesk desk{a_code, {.places = 2, .places_of_each = 1}};
    EXPECT_EQ(desk.ask("first", kNow)->status, 200);
    EXPECT_EQ(desk.ask("first", kNow)->status, 429);
    EXPECT_EQ(desk.ask("second", kNow)->status, 200);
    EXPECT_FALSE(desk.ask("third", kNow));
}

TEST(CodeDeskTest, ANetworkThatGivesNoCodeTakesUpNoPlace) {
    auto is_down = true;
    CodeDesk desk{[&is_down] { return is_down ? std::nullopt : a_code(); }, {.places = 1}};
    EXPECT_EQ(desk.ask("someone", kNow)->status, 503);
    is_down = false;
    EXPECT_EQ(desk.ask("someone", kNow)->status, 200);
}

}  // namespace
}  // namespace vw::nexus
