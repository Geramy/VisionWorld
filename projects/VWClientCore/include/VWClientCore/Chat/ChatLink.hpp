#pragma once

#include <VWClientCore/Chat/ChatDraft.hpp>
#include <VWClientCore/Chat/ChatLog.hpp>
#include <VWShared/Chat/MessageText.hpp>
#include <VWShared/Core/Ids.hpp>

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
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
    std::atomic<bool> covers_rude_words_ = true;
    std::mutex mutex_;
    ChatLog log_;
    std::vector<Outgoing> waiting_;
    std::uint64_t drafts_ = 0;
};

}  // namespace vw::client
