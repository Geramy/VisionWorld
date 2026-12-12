#pragma once

#include <VWLand/Mail/IMailStore.hpp>

#include <map>

namespace vw::land {

/// Keeps messages for as long as the program runs.
class MemoryMailStore : public IMailStore<MemoryMailStore> {
private:
    friend class IMailStore<MemoryMailStore>;

    struct Waiting {
        Mail mail;
        std::int64_t since_ms = 0;
    };

    [[nodiscard]] Keeping do_keep(const Letter& letter);
    bool do_forget(PersonId reader, MessageId message);
    [[nodiscard]] std::optional<std::vector<Mail>> do_waiting_for(PersonId reader) const;
    bool do_expire(std::int64_t sent_before_ms, std::int64_t now_ms);

    std::map<PersonId, std::vector<Waiting>> waiting_;
};

}  // namespace vw::land
