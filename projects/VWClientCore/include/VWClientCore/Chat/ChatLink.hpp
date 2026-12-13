#pragma once

#include <VWClientCore/Chat/ChatDraft.hpp>
#include <VWClientCore/Chat/ChatLog.hpp>
#include <VWShared/Chat/MessageText.hpp>
#include <VWShared/Core/Ids.hpp>

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace vw::client {

/// Keeps the conversations of the player while the app runs, through visits and lost
/// connections, and carries what they write to the network thread. For any thread.
class ChatLink {
public:
    struct Outgoing {
        std::uint64_t number = 0;
        ChatDraft draft;
    };

    /// Calls `use` with the ChatLog, alone.
    template <typename Use>
    auto with_log(const Use& use) {
        const std::scoped_lock lock{mutex_};
        return use(log_);
    }

    /// Returns false when nothing is left of the text once it is cleaned, or it is too long.
    bool write(const chat::Audience& audience, std::string_view typed) {
        auto text = chat::MessageText::from(typed);
        if (!chat::MessageText::is_valid(text)) {
            return false;
        }
        const std::scoped_lock lock{mutex_};
        log_.write(++drafts_, audience, text);
        waiting_.push_back({drafts_, {audience, std::move(text)}});
        return true;
    }

    /// Called when the player wants to write to a friend they look at, on the thread where
    /// they chose that. Set it before the world opens.
    void on_turning_to(std::function<void(PersonId)> action) { turn_to_ = std::move(action); }
    void turn_to(PersonId person) const { turn_to_(person); }

    /// Whom the player wants to report, and for which of their things, if it is for one.
    struct Suspect {
        PersonId person{};
        std::string name{};
        ThingId thing{};
    };
    /// The same for someone they want to report.
    void on_reporting(std::function<void(const Suspect&)> action) {
        begin_report_ = std::move(action);
    }
    void begin_report(const Suspect& suspect) const { begin_report_(suspect); }

    /// Reports the last messages of a person in a conversation.
    void report(PersonId person, const chat::Audience& audience, chat::ReportReason reason) {
        const std::scoped_lock lock{mutex_};
        reports_.push_back(log_.report_about(person, audience, reason));
    }
    /// Reports what a person has put on land.
    void report(PersonId owner, ThingId thing, chat::ReportReason reason) {
        const std::scoped_lock lock{mutex_};
        reports_.push_back({.person = owner, .reason = reason, .thing = thing});
    }
    [[nodiscard]] std::vector<chat::Report> take_reports() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(reports_, {});
    }
    void reported(std::optional<chat::Refusal> refusal) {
        const std::scoped_lock lock{mutex_};
        report_answer_ = refusal;
    }
    /// What the server said to the last report, once: nothing inside when it was taken.
    [[nodiscard]] std::optional<std::optional<chat::Refusal>> take_report_answer() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(report_answer_, std::nullopt);
    }

    /// Whether rude words are covered, until the player uncovers them. They are at first.
    void cover_rude_words(bool is_on) { covers_rude_words_ = is_on; }
    [[nodiscard]] bool covers_rude_words() const { return covers_rude_words_; }

    /// What has to be sent since the last call.
    [[nodiscard]] std::vector<Outgoing> take_waiting() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(waiting_, {});
    }

private:
    std::function<void(PersonId)> turn_to_ = [](PersonId) {};
    std::function<void(const Suspect&)> begin_report_ = [](const Suspect&) {};
    std::atomic<bool> covers_rude_words_ = true;
    std::mutex mutex_;
    ChatLog log_;
    std::vector<Outgoing> waiting_;
    std::vector<chat::Report> reports_;
    std::optional<std::optional<chat::Refusal>> report_answer_;
    std::uint64_t drafts_ = 0;
};

}  // namespace vw::client
