#pragma once

#include <VWLand/Mail/IMailStore.hpp>

#include <map>
#include <mutex>

namespace vw::land {

/// Keeps messages for as long as the program runs.
class MemoryMailStore : public IMailStore<MemoryMailStore> {
public:
    [[nodiscard]] const std::vector<FiledReport>& reports() const { return reports_; }
    /// For tests, as there is no other program that could. Any thread may call it.
    void order(const SuspensionOrder& order) {
        const std::scoped_lock lock{mutex_};
        orders_.push_back(order);
    }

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

    [[nodiscard]] bool do_file(const FiledReport& filed);
    bool do_forget_all_of(PersonId person);
    [[nodiscard]] std::vector<SuspensionOrder> do_orders() {
        const std::scoped_lock lock{mutex_};
        return orders_;
    }
    void do_finish(const SuspensionOrder& order) {
        const std::scoped_lock lock{mutex_};
        std::erase(orders_, order);
    }

    std::map<PersonId, std::vector<Waiting>> waiting_;
    std::vector<FiledReport> reports_;
    std::mutex mutex_;
    std::vector<SuspensionOrder> orders_;
};

}  // namespace vw::land
