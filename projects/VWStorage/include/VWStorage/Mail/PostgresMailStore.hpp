#pragma once

#include <VWLand/Mail/IMailStore.hpp>
#include <VWStorage/Postgres/Connection.hpp>

#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::storage {

/// Keeps waiting messages in PostgreSQL. Belongs to one thread at a time, and connects by
/// itself when it must. It never reports anything that a message says.
class PostgresMailStore : public land::IMailStore<PostgresMailStore> {
public:
    using Report = std::function<void(const std::string& problem)>;

    /// `report` hears of each new problem once, and an empty text when it is over.
    explicit PostgresMailStore(DatabaseAddress address, Report report = {})
        : address_(std::move(address)), report_(std::move(report)) {}

private:
    friend class land::IMailStore<PostgresMailStore>;

    [[nodiscard]] Keeping do_keep(const land::Letter& letter);
    bool do_forget(PersonId reader, MessageId message);
    [[nodiscard]] std::optional<std::vector<land::Mail>> do_waiting_for(PersonId reader);
    bool do_expire(std::int64_t sent_before_ms, std::int64_t now_ms);

    [[nodiscard]] bool do_file(const land::FiledReport& filed);
    bool do_forget_all_of(PersonId person);
    [[nodiscard]] std::vector<land::SuspensionOrder> do_orders();
    void do_finish(const land::SuspensionOrder& order);

    /// Calls `work` with a connection. False when the database did not do it.
    template <typename Work>
    bool attempt(const char* what, const Work& work);
    void note(const std::string& problem);

    DatabaseAddress address_;
    Report report_;
    std::string last_problem_;
    std::optional<Connection> connection_;
};

}  // namespace vw::storage
