#include "../Support/TestDatabase.hpp"

#include <VWStorage/Mail/PostgresMailStore.hpp>
#include <VWStorage/Mail/ReportShelf.hpp>

namespace vw::storage {
namespace {

land::FiledReport report(std::uint64_t id, std::int64_t at, chat::ReportReason reason) {
    chat::Message message;
    message.from = PersonId{2};
    message.name = "Bob";
    message.text = "';\n--";
    message.sent_at_ms = 3;
    message.audience = PersonId{2};
    return {.id = MessageId{id},
            .reporter = PersonId{1},
            .made_at_ms = at,
            .name = "Bob",
            .report = {PersonId{2}, reason, {message, message}}};
}

class ReportShelfTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        if (!IsSkipped()) {
            make_tables();
            connection_.emplace(address());
        }
    }

    std::optional<Connection> connection_;
};

TEST_F(ReportShelfTest, DangerComesFirstAndNothingIsFiledTwice) {
    ReportShelf shelf{*connection_};
    const auto insult = report(1, 10, chat::ReportReason::Insults);
    const auto threat = report(~std::uint64_t{0}, 20, chat::ReportReason::Threats);
    PostgresMailStore store{address()};
    EXPECT_TRUE(store.file(insult));
    EXPECT_TRUE(store.file(insult));
    EXPECT_TRUE(store.file(threat));
    const auto all = shelf.all();
    ASSERT_EQ(all.size(), 2U);
    EXPECT_EQ(all[0].id, threat.id);
    EXPECT_EQ(all[1].report, insult.report);
    EXPECT_EQ(all[1].name, "Bob");
    EXPECT_TRUE(shelf.close(insult.id));
    EXPECT_FALSE(shelf.close(insult.id));
    EXPECT_EQ(count("SELECT count(*) FROM reported_messages"), 2);
    shelf.forget_before(21);
    EXPECT_TRUE(shelf.all().empty());
}

TEST_F(ReportShelfTest, KeepsWhichThingAndWhichFileItIsAbout) {
    ReportShelf shelf{*connection_};
    auto box = report(1, 10, chat::ReportReason::Other);
    box.report.thing = ThingId{~std::uint64_t{0}};
    box.report.messages.clear();
    auto bench = box;
    bench.id = MessageId{2};
    bench.made_at_ms = 20;
    bench.import = land::FiledReport::Import{{}, PersonId{3}, "Zoë"};
    bench.import->model.fill(0xAB);
    shelf.file(box);
    shelf.file(bench);
    const auto all = shelf.all();
    ASSERT_EQ(all.size(), 2U);
    EXPECT_EQ(all[0].report, box.report);
    EXPECT_FALSE(all[0].import);
    EXPECT_EQ(all[1].import, bench.import);
}

}  // namespace
}  // namespace vw::storage
