#include <VWNexusNet/Desk/CodeDesk.hpp>

#include <VWSchemas/nexus/WorldCode_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

std::optional<std::string> a_code() {
    return "12345678";
}

TEST(CodeDeskTest, HandsOutACode) {
    CodeDesk desk{a_code, {}};
    const auto answer = desk.ask("192.0.2.1");
    EXPECT_EQ(answer.status, 200);
    const auto code = packets::TablePayload<wire::WorldCode>::parse(answer.body);
    ASSERT_TRUE(code);
    EXPECT_EQ(code->table().invite()->str(), "12345678");
}

TEST(CodeDeskTest, OneAddressCannotAskTooOften) {
    CodeDesk desk{a_code, {2, 100}};
    EXPECT_EQ(desk.ask("192.0.2.1").status, 200);
    EXPECT_EQ(desk.ask("192.0.2.1").status, 200);
    EXPECT_EQ(desk.ask("192.0.2.1").status, 429);
    EXPECT_EQ(desk.ask("192.0.2.2").status, 200);
}

TEST(CodeDeskTest, ManyAddressesTogetherCannotEither) {
    CodeDesk desk{a_code, {10, 3}};
    for (const auto* address : {"192.0.2.1", "192.0.2.2", "192.0.2.3"}) {
        EXPECT_EQ(desk.ask(address).status, 200);
    }
    EXPECT_EQ(desk.ask("192.0.2.4").status, 503);
}

TEST(CodeDeskTest, SaysSoWhenTheNetworkGivesNoCode) {
    CodeDesk desk{[] { return std::nullopt; }, {}};
    EXPECT_EQ(desk.ask("192.0.2.1").status, 503);
}

}  // namespace
}  // namespace vw::nexus
