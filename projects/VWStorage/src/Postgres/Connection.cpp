#include <VWStorage/Postgres/Connection.hpp>

#include <poll.h>

#include <array>
#include <cerrno>
#include <vector>

namespace vw::storage {
namespace {

constexpr int kLookAgainMs = 500;

}  // namespace

Connection::Connection(const DatabaseAddress& address) {
    // What stands before the address can be changed by it.
    constexpr std::array kNames{"connect_timeout", "application_name", "dbname",
                                static_cast<const char*>(nullptr)};
    const std::array values{"5", "vision-world", address.secret_text().c_str(),
                            static_cast<const char*>(nullptr)};
    connection_.reset(PQconnectdbParams(kNames.data(), values.data(), 1));
    if (connection_ == nullptr || PQstatus(connection_.get()) != CONNECTION_OK) {
        fail("Cannot connect");
    }
    PQsetNoticeProcessor(connection_.get(), [](void*, const char*) {}, nullptr);
    if (PQsetnonblocking(connection_.get(), 1) != 0) {
        fail("Cannot connect");
    }
    // The database gives up before we do, so that it does not finish something we no
    // longer wait for. Nothing is called stored before it is on disk.
    run("SELECT set_config('statement_timeout', '8s', false), "
        "set_config('lock_timeout', '5s', false), "
        "set_config('idle_in_transaction_session_timeout', '10s', false), "
        "set_config('synchronous_commit', 'on', false)");
}

Rows Connection::run(const char* sql, const Parameters& parameters) {
    std::vector<const char*> values;
    std::vector<int> lengths;
    std::vector<int> formats;
    for (const auto& value : parameters.values()) {
        values.push_back(value.is_null ? nullptr : value.bytes.c_str());
        lengths.push_back(static_cast<int>(value.bytes.size()));
        formats.push_back(value.is_binary ? 1 : 0);
    }
    if (PQsendQueryParams(connection_.get(), sql, static_cast<int>(values.size()), nullptr,
                          values.data(), lengths.data(), formats.data(), 1) == 0) {
        fail("Cannot ask");
    }
    return take_answer(kPatience);
}

void Connection::run_script(const std::string& sql) {
    run("SELECT set_config('statement_timeout', '0', true)");
    if (PQsendQuery(connection_.get(), sql.c_str()) == 0) {
        fail("Cannot ask");
    }
    static_cast<void>(take_answer(std::chrono::hours{24}));
}

void Connection::wait_for_answer(std::chrono::seconds patience) {
    auto* connection = connection_.get();
    auto last_heard = std::chrono::steady_clock::now();
    while (true) {
        const auto unsent = PQflush(connection);
        if (unsent < 0) {
            fail("Lost the connection");
        }
        if (unsent == 0 && PQisBusy(connection) == 0) {
            return;
        }
        if (std::chrono::steady_clock::now() - last_heard > patience) {
            // Close it, as the answer may still come and fit no later question.
            connection_.reset();
            throw DatabaseError{DatabaseError::Kind::TryAgain, "The database does not answer"};
        }
        pollfd socket{.fd = PQsocket(connection),
                      .events = static_cast<short>(unsent > 0 ? POLLIN | POLLOUT : POLLIN),
                      .revents = 0};
        const auto ready = ::poll(&socket, 1, kLookAgainMs);
        if (ready < 0 && errno != EINTR) {
            fail("Lost the connection");
        }
        if (ready > 0) {
            if (PQconsumeInput(connection) == 0) {
                fail("Lost the connection");
            }
            last_heard = std::chrono::steady_clock::now();
        }
    }
}

Rows Connection::take_answer(std::chrono::seconds patience) {
    Rows answer{nullptr};
    DatabaseError::Kind kind{};
    std::string problem;
    const auto next_result = [&] {
        wait_for_answer(patience);
        return PQgetResult(connection_.get());
    };
    while (auto* result = next_result()) {
        Rows next{result};
        const auto status = PQresultStatus(result);
        const auto is_good = status == PGRES_COMMAND_OK || status == PGRES_TUPLES_OK;
        if (!is_good && problem.empty()) {
            const auto* state = PQresultErrorField(result, PG_DIAG_SQLSTATE);
            kind = DatabaseError::kind_of(state == nullptr ? "" : state);
            problem = std::string{"The database says: "} + PQresultErrorMessage(result);
        }
        answer = std::move(next);
    }
    if (!problem.empty()) {
        throw DatabaseError{kind, problem};
    }
    if (PQstatus(connection_.get()) != CONNECTION_OK) {
        fail("Lost the connection");
    }
    return answer;
}

void Connection::fail(const std::string& what) {
    const std::string reason = connection_ == nullptr ? "" : PQerrorMessage(connection_.get());
    throw DatabaseError{DatabaseError::Kind::TryAgain, what + ": " + reason};
}

}  // namespace vw::storage
