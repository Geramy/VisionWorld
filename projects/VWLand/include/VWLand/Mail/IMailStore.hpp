#pragma once

#include <VWLand/Mail/FiledReport.hpp>
#include <VWLand/Mail/Letter.hpp>
#include <VWLand/Mail/Mail.hpp>
#include <VWLand/Mail/SuspensionOrder.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::land {

/// CRTP base of what keeps messages until they are read, or too old, what people
/// reported, and what was decided about it. Derived provides:
///   Keeping do_keep(const Letter& letter);
///   bool do_forget(PersonId reader, MessageId message);
///   std::optional<std::vector<Mail>> do_waiting_for(PersonId reader);
///   bool do_expire(std::int64_t sent_before_ms, std::int64_t now_ms);
///   bool do_file(const FiledReport& filed);
///   bool do_forget_all_of(PersonId person);
///   std::vector<SuspensionOrder> do_orders();
///   void do_finish(const SuspensionOrder& order);
/// All may take long, so they do not belong on the thread of the world's tick.
template <typename Derived>
class IMailStore {
public:
    /// More than this never wait for one person.
    static constexpr std::size_t kMostWaiting = 500;
    /// How long a report is kept, if nobody has dealt with it.
    static constexpr std::chrono::hours kReportsKept{90 * 24};

    enum class Keeping : std::uint8_t {
        Kept,
        /// For a letter to one reader for whom too many wait. Of more readers, those are
        /// left out.
        Full,
        Unreachable,
    };

    [[nodiscard]] Keeping keep(const Letter& letter) { return self().do_keep(letter); }

    /// The message was read. Returns false when it could not be done now.
    bool forget(PersonId reader, MessageId message) {
        return self().do_forget(reader, message);
    }

    /// Oldest first. Empty when they cannot be read now.
    [[nodiscard]] std::optional<std::vector<Mail>> waiting_for(PersonId reader) {
        return self().do_waiting_for(reader);
    }

    /// Gives up messages that nobody read. Who wrote one to a friend gets a notice, which
    /// waits as long again. Also forgets old reports. Returns false when it could not be done now.
    bool expire(std::int64_t sent_before_ms, std::int64_t now_ms) {
        return self().do_expire(sent_before_ms, now_ms);
    }

    /// Returns false when it could not be done now.
    [[nodiscard]] bool file(const FiledReport& filed) { return self().do_file(filed); }

    /// For someone who is no more: what waits for them or from them, and what they reported.
    /// What others reported about them stays. Returns false when it could not be done now;
    /// expire() does it later.
    bool forget_all_of(PersonId person) { return self().do_forget_all_of(person); }

    /// What the server still has to do, oldest first. Empty too when it cannot be read now.
    [[nodiscard]] std::vector<SuspensionOrder> orders() { return self().do_orders(); }
    /// It is done. If that cannot be noted now, the order comes again.
    void finish(const SuspensionOrder& order) { self().do_finish(order); }

protected:
    IMailStore() = default;
    ~IMailStore() = default;
    IMailStore(const IMailStore&) = default;
    IMailStore& operator=(const IMailStore&) = default;

private:
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
};

}  // namespace vw::land
