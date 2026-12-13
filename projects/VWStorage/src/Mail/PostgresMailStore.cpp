#include <VWStorage/Mail/PostgresMailStore.hpp>

#include <VWStorage/Mail/OrderShelf.hpp>
#include <VWStorage/Mail/ReportShelf.hpp>

#include <variant>

namespace vw::storage {
namespace {

enum Kind : std::int16_t { kFriend = 1, kGroup = 2, kNotice = 3 };

}  // namespace

template <typename Work>
bool PostgresMailStore::attempt(const char* what, const Work& work) {
    try {
        if (!connection_) {
            connection_.emplace(address_);
        }
        work(*connection_);
        note({});
        return true;
    } catch (const DatabaseError& error) {
        // PostgreSQL's own words can quote a message.
        note(std::string{what} + (error.kind() == DatabaseError::Kind::TryAgain
                                      ? ": the database does not answer"
                                      : ": the database refused it"));
        connection_.reset();
        return false;
    }
}

PostgresMailStore::Keeping PostgresMailStore::do_keep(const land::Letter& letter) {
    if (letter.readers.empty()) {
        return Keeping::Kept;
    }
    const auto& message = letter.message;
    const auto* group = std::get_if<GroupId>(&message.audience);
    std::int64_t kept = 0;
    const auto is_done = attempt("Keeping a message", [&](Connection& open) {
        // After a lost answer the same letter can come again.
        kept = open.run("INSERT INTO mail "
                        "SELECT reader, $2, $3, $4, $5, $6, $7, $7, $8 "
                        "FROM unnest($1::bigint[]) AS reader "
                        "WHERE (SELECT count(*) FROM mail WHERE mail.reader = reader.reader) < $9 "
                        "ON CONFLICT DO NOTHING",
                        Parameters{letter.readers, message.id, group == nullptr ? kFriend : kGroup,
                                   group == nullptr ? static_cast<std::uint64_t>(message.from)
                                                    : static_cast<std::uint64_t>(*group),
                                   message.from, message.name, message.sent_at_ms, message.text,
                                   kMostWaiting})
                   .changed();
    });
    if (!is_done) {
        return Keeping::Unreachable;
    }
    return kept == 0 && letter.readers.size() == 1 ? Keeping::Full : Keeping::Kept;
}

bool PostgresMailStore::do_forget(PersonId reader, MessageId message) {
    return attempt("Forgetting a message", [&](Connection& open) {
        open.run("DELETE FROM mail WHERE reader = $1 AND id = $2", Parameters{reader, message});
    });
}

std::optional<std::vector<land::Mail>> PostgresMailStore::do_waiting_for(PersonId reader) {
    std::vector<land::Mail> all;
    const auto is_done = attempt("Fetching messages", [&](Connection& open) {
        const auto rows = open.run("SELECT id, kind, about, writer, writer_name, sent_at, body "
                                   "FROM mail WHERE reader = $1 ORDER BY waits_since, id",
                                   Parameters{reader});
        for (int row = 0; row < rows.size(); ++row) {
            const auto kind = rows.integer(row, 1);
            all.push_back({.message = {.id = rows.id<MessageId>(row, 0),
                                       .audience = kind == kGroup
                                                       ? chat::Audience{rows.id<GroupId>(row, 2)}
                                                       : chat::Audience{rows.id<PersonId>(row, 2)},
                                       .from = rows.id<PersonId>(row, 3),
                                       .name = rows.text(row, 4),
                                       .sent_at_ms = rows.integer(row, 5),
                                       .text = rows.text(row, 6)},
                           .is_notice = kind == kNotice});
        }
    });
    return is_done ? std::optional{std::move(all)} : std::nullopt;
}

bool PostgresMailStore::do_expire(std::int64_t sent_before_ms, std::int64_t now_ms) {
    return attempt("Giving up messages", [&](Connection& open) {
        open.run("WITH lost AS (DELETE FROM mail WHERE waits_since < $1 RETURNING *) "
                 "INSERT INTO mail SELECT writer, id, 3, reader, writer, '', sent_at, $2, '' "
                 "FROM lost WHERE kind = 1 ON CONFLICT DO NOTHING",
                 Parameters{sent_before_ms, now_ms});
        const std::chrono::milliseconds kept = kReportsKept;
        ReportShelf{open}.forget_before(now_ms - kept.count());
        open.run("DELETE FROM mail WHERE reader NOT IN (SELECT person FROM people) "
                 "OR writer NOT IN (SELECT person FROM people)");
        open.run("DELETE FROM reports WHERE reporter NOT IN (SELECT person FROM people)");
    });
}

bool PostgresMailStore::do_file(const land::FiledReport& filed) {
    return attempt("Filing a report", [&](Connection& open) { ReportShelf{open}.file(filed); });
}

bool PostgresMailStore::do_forget_all_of(PersonId person) {
    return attempt("Forgetting a person", [&](Connection& open) {
        open.run("DELETE FROM mail WHERE reader = $1 OR writer = $1 OR (kind <> 2 AND about = $1)",
                 Parameters{person});
        open.run("DELETE FROM reports WHERE reporter = $1", Parameters{person});
    });
}

void PostgresMailStore::note(const std::string& problem) {
    if (problem != last_problem_ && report_) {
        report_(problem);
    }
    last_problem_ = problem;
}

std::vector<land::SuspensionOrder> PostgresMailStore::do_orders() {
    std::vector<land::SuspensionOrder> orders;
    attempt("Reading orders", [&](Connection& open) { orders = OrderShelf{open}.all(); });
    return orders;
}

void PostgresMailStore::do_finish(const land::SuspensionOrder& order) {
    attempt("Finishing an order", [&](Connection& open) { OrderShelf{open}.remove(order.id); });
}

}  // namespace vw::storage
