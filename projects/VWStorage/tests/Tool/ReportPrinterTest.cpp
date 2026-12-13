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

}  // namespace
}  // namespace vw::storage
