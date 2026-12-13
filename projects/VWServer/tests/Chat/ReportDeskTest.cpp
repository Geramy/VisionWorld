#include <VWServer/Chat/ReportDesk.hpp>

#include <gtest/gtest.h>

#include <optional>
#include <variant>

namespace vw::server {
namespace {

using chat::Refusal;

constexpr PersonId kAnn{1};
constexpr PersonId kBob{2};

class ReportDeskTest : public testing::Test {
protected:
    chat::Message received(const std::string& text) {
        chat::Message message{.id = MessageId{++last_id_}, .audience = chat::Nearby{}, .from = kBob,
                              .name = "Bob", .sent_at_ms = 5, .text = text};
        sealer_.seal(message, kAnn, now_);
        return message;
    }

    std::optional<land::FiledReport> kept(const chat::Report& report) {
        auto taken = desk_.take(kAnn, report, books_, sealer_, now_);
        auto* filed = std::get_if<land::FiledReport>(&taken);
        return filed != nullptr ? std::optional{*filed} : std::nullopt;
    }
    std::optional<Refusal> refusal(PersonId reporter, const chat::Report& report) {
        const auto taken = desk_.take(reporter, report, books_, sealer_, now_);
        const auto* why = std::get_if<Refusal>(&taken);
        return why != nullptr ? std::optional{*why} : std::nullopt;
    }

    std::uint64_t last_id_ = 0;
    TimePoint now_{std::chrono::hours{1}};
    ChatRules rules_;
    Sealer sealer_;
    ReportDesk desk_{rules_};
    land::LandBooks books_;
};

TEST_F(ReportDeskTest, KeepsOnlyWhatTheServerSent) {
    chat::Report report{kBob, chat::ReportReason::Insults, {received("1"), received("2")}};
    report.messages[1].text = "much worse";
    const auto filed = kept(report);
    ASSERT_TRUE(filed);
    EXPECT_EQ(filed->reporter, kAnn);
    EXPECT_EQ(filed->report.person, kBob);
    EXPECT_NE(filed->id, MessageId{});
    ASSERT_EQ(filed->report.messages.size(), 1U);
    EXPECT_EQ(filed->report.messages.front().text, "1");
}

TEST_F(ReportDeskTest, TheNameComesFromTheServer) {
    land::PeopleChanges named;
    named.people.put.push_back({.id = kBob, .name = "Bob", .suspended = {}});
    books_.people.apply(named);
    const auto filed = kept({kBob, chat::ReportReason::Name, {}});
    ASSERT_TRUE(filed);
    EXPECT_EQ(filed->name, "Bob");
}

TEST_F(ReportDeskTest, MessagesOfSomeoneElseSayNothing) {
    const auto filed = kept({PersonId{3}, chat::ReportReason::Other, {received("1")}});
    ASSERT_TRUE(filed);
    EXPECT_TRUE(filed->report.messages.empty());
}

TEST_F(ReportDeskTest, AThingBringsItsOwnerAndWhoImportedItWhateverTheAppSays) {
    constexpr PersonId kCat{3};
    things::ModelForm bench{.bytes = 5'000, .triangles = 12, .made = {1'500, 800, 600}};
    bench.file.fill(7);
    land::LandChanges known;
    known.people.people.put.push_back({.id = kBob, .name = "Bob", .suspended = {}});
    known.people.people.put.push_back({.id = kCat, .name = "Cat", .suspended = {}});
    known.models.put.push_back({.form = bench, .importer = kCat});
    known.things.put.push_back({.thing = {.id = ThingId{8}, .owner = kBob}});
    known.things.put.push_back({.thing = {.id = ThingId{9}, .form = {.model = bench}, .owner = kBob}});
    books_.apply(known);

    const auto about_bench = kept({PersonId{5}, chat::ReportReason::Sexual, {received("1")}, ThingId{9}});
    ASSERT_TRUE(about_bench);
    EXPECT_EQ(about_bench->report.person, kBob);
    EXPECT_EQ(about_bench->name, "Bob");
    EXPECT_EQ(about_bench->report.thing, ThingId{9});
    EXPECT_EQ(about_bench->import, (land::FiledReport::Import{bench.file, kCat, "Cat"}));

    const auto about_box = kept({kBob, chat::ReportReason::Other, {}, ThingId{8}});
    ASSERT_TRUE(about_box);
    EXPECT_FALSE(about_box->import);
    const auto about_gone = kept({kBob, chat::ReportReason::Other, {}, ThingId{10}});
    ASSERT_TRUE(about_gone);
    EXPECT_EQ(about_gone->report.person, kBob);
    EXPECT_FALSE(about_gone->import);
}

TEST_F(ReportDeskTest, NobodyReportsWithoutEnd) {
    const chat::Report report{kBob, chat::ReportReason::Other, {}};
    EXPECT_EQ(refusal(PersonId{}, report), Refusal::GuestsOnlyRead);
    for (std::size_t i = 0; i < rules_.reports_in_a_row; ++i) {
        EXPECT_FALSE(refusal(kAnn, report));
    }
    EXPECT_EQ(refusal(kAnn, report), Refusal::TooOften);
    now_ += rules_.time_per_report;
    EXPECT_FALSE(refusal(kAnn, report));
}

}  // namespace
}  // namespace vw::server
