#pragma once

#include <VWLand/Mail/FiledReport.hpp>
#include <VWLand/Office/LandBooks.hpp>
#include <VWServer/Chat/ChatRules.hpp>
#include <VWServer/Chat/Sealer.hpp>
#include <VWServer/Presence/ArrivalLimit.hpp>
#include <VWShared/Chat/Refusal.hpp>
#include <VWShared/Chat/Report.hpp>

#include <variant>

namespace vw::server {

/// Checks reports before they are kept.
class ReportDesk {
public:
    explicit ReportDesk(const ChatRules& rules)
        : limit_(rules.reports_in_a_row, rules.time_per_report) {}

    /// The report with only the messages that the server once sent to this reader, or why it
    /// is not taken. One without any messages left still says who and why. Whose a thing is and
    /// who imported it is taken from `books`.
    [[nodiscard]] std::variant<land::FiledReport, chat::Refusal> take(
        PersonId reporter, const chat::Report& report, const land::LandBooks& books, Sealer& sealer,
        TimePoint now);

private:
    ArrivalLimit limit_;
};

}  // namespace vw::server
