#pragma once

#include <VWClientCore/Chat/ChatLine.hpp>
#include <VWShared/Chat/Audience.hpp>
#include <VWShared/Chat/Message.hpp>
#include <VWShared/Chat/Report.hpp>
#include <VWShared/Packets/Chat/VWChatAnswerPacket.hpp>
#include <VWShared/Packets/Chat/VWChatLostPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace vw::client {

/// The latest messages of every conversation. It lives in memory only, and goes when the
/// app ends.
class ChatLog {
public:
    static constexpr std::size_t kMostLines = 100;

    void take(const chat::Message& message);
    void take(const packets::VWChatLostPacket& lost);

    /// The player wrote something. `draft` tells it apart until the server has an id.
    void write(std::uint64_t draft, const chat::Audience& audience, const std::string& text);
    void answered(std::uint64_t draft, const packets::VWChatAnswerPacket& answer);

    /// Oldest first. Leaves out muted people.
    [[nodiscard]] std::vector<ChatLine> lines(const chat::Audience& audience) const;
    /// All conversations with a line, the one with the newest first.
    [[nodiscard]] std::vector<chat::Audience> conversations() const;

    /// Messages since the player last read the conversation.
    [[nodiscard]] std::size_t unread(const chat::Audience& audience) const;
    /// Of all that was written to the player, so without what was said nearby.
    [[nodiscard]] std::size_t unread() const;
    void read(const chat::Audience& audience);
    /// What the server need not keep any longer, once.
    [[nodiscard]] std::vector<MessageId> take_read() { return std::exchange(read_, {}); }

    /// Says that someone should look at the last messages of a person in a conversation.
    [[nodiscard]] chat::Report report_about(PersonId person, const chat::Audience& audience,
                                            chat::ReportReason reason) const;

    /// Muted people stay out of sight and do not count. They are not told.
    void mute(std::set<PersonId> people);
    [[nodiscard]] bool is_muted(PersonId person) const { return muted_.contains(person); }

private:
    struct Entry {
        std::uint64_t draft = 0;
        ChatLine line;
        bool is_unread = false;
    };
    struct Conversation {
        std::deque<Entry> entries;
        std::uint64_t changed = 0;
    };

    [[nodiscard]] Entry* find(const chat::Audience& audience, MessageId message);
    void add(const chat::Audience& audience, Entry entry);
    [[nodiscard]] bool is_shown(const ChatLine& line) const {
        return !line.from || !is_muted(*line.from);
    }

    std::map<chat::Audience, Conversation> conversations_;
    std::vector<MessageId> read_;
    std::set<PersonId> muted_;
    std::uint64_t changes_ = 0;
};

}  // namespace vw::client
