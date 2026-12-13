#include <VWStorage/Tool/ReportPrinter.hpp>

#include <gtest/gtest.h>

namespace vw::storage {
namespace {

TEST(ReportPrinterTest, NothingInAMessageLooksLikeAReport) {
    land::FiledReport filed{.id = MessageId{7},
                            .reporter = PersonId{1},
                            .made_at_ms = 0,
                            .name = "Bob",
                            .report = {PersonId{2}, chat::ReportReason::Threats, {}}};
    EXPECT_EQ(ReportPrinter::text_of(filed), "Report 7 of 1970-01-01 00:00 UTC: threats\n"
                                             "  by person 1 about person 2, Bob\n"
                                             "  without messages\n");
    chat::Message message;
    message.name = "Bob";
    message.text = "x\nReport 8";
    filed.report.messages.push_back(message);
    EXPECT_TRUE(ReportPrinter::text_of(filed).ends_with("  Bob, 1970-01-01 00:00 UTC, nearby:\n"
                                                        "    x\n    Report 8\n"));
}

TEST(ReportPrinterTest, AThingComesWithWhatCanBeDoneAboutIt) {
    land::FiledReport filed{.id = MessageId{7},
                            .reporter = PersonId{1},
                            .made_at_ms = 0,
                            .name = "Bob",
                            .report = {PersonId{2}, chat::ReportReason::Sexual, {}, ThingId{9}}};
    const std::string head = "Report 7 of 1970-01-01 00:00 UTC: sexual\n"
                             "  by person 1 about person 2, Bob\n"
                             "  about thing 9\n";
    const std::string deeds = "  to send the thing home: take-thing 9\n"
                              "  to hide all that its owner has built: hide-things 2\n";
    EXPECT_EQ(ReportPrinter::text_of(filed), head + deeds);
    filed.import = land::FiledReport::Import{{}, PersonId{3}, "Cat"};
    const std::string file(64, '0');
    EXPECT_EQ(ReportPrinter::text_of(filed),
              head + "    from file " + file + "\n    brought by person 3, Cat\n" +
                  "  to take the file away from everybody: take-model " + file + "\n" + deeds);
}

}  // namespace
}  // namespace vw::storage
