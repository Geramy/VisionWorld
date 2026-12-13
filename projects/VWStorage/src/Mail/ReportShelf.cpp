#include <VWStorage/Mail/ReportShelf.hpp>

#include <VWStorage/Postgres/Transaction.hpp>

#include <cstddef>
#include <utility>

namespace vw::storage {

void ReportShelf::file(const land::FiledReport& filed) {
    const auto& report = filed.report;
    Transaction all{connection_};
    const auto is_new = connection_.run(
        "INSERT INTO reports VALUES ($1, $2, $3, $4, $5, $6) ON CONFLICT DO NOTHING",
        Parameters{filed.id, filed.made_at_ms, filed.reporter, report.person, report.reason,
                   filed.name})
                            .changed() != 0;
    for (std::size_t i = 0; is_new && i < report.messages.size(); ++i) {
        const auto& message = report.messages[i];
        connection_.run("INSERT INTO reported_messages VALUES ($1, $2, $3, $4, $5, $6)",
                        Parameters{filed.id, i, message.audience.index(), message.name,
                                   message.sent_at_ms, message.text});
    }
    all.commit();
}

std::vector<land::FiledReport> ReportShelf::all() {
    std::vector<land::FiledReport> reports;
    const auto rows =
        connection_.run("SELECT id, made_at, reporter, reported, reason, name FROM reports "
                        "ORDER BY reason NOT IN (2, 4), made_at");
    for (int row = 0; row < rows.size(); ++row) {
        land::FiledReport filed{
            .id = rows.id<MessageId>(row, 0),
            .reporter = rows.id<PersonId>(row, 2),
            .made_at_ms = rows.integer(row, 1),
            .name = rows.text(row, 5),
            .report = {rows.id<PersonId>(row, 3),
                       static_cast<chat::ReportReason>(rows.integer(row, 4)), {}}};
        const auto messages = connection_.run("SELECT writer_name, sent_at, body, kind "
                                              "FROM reported_messages WHERE report = $1 "
                                              "ORDER BY number", Parameters{filed.id});
        for (int one = 0; one < messages.size(); ++one) {
            chat::Message message;
            message.from = filed.report.person;
            message.name = messages.text(one, 0);
            message.sent_at_ms = messages.integer(one, 1);
            message.text = messages.text(one, 2);
            if (messages.integer(one, 3) == 1) {
                message.audience = message.from;
            } else if (messages.integer(one, 3) == 2) {
                // Which group it was is not kept.
                message.audience = GroupId{};
            }
            filed.report.messages.push_back(std::move(message));
        }
        reports.push_back(std::move(filed));
    }
    return reports;
}

bool ReportShelf::close(MessageId id) {
    return connection_.run("DELETE FROM reports WHERE id = $1", Parameters{id}).changed() != 0;
}

void ReportShelf::forget_before(std::int64_t made_before_ms) {
    connection_.run("DELETE FROM reports WHERE made_at < $1", Parameters{made_before_ms});
}

}  // namespace vw::storage
