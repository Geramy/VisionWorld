#include <VWClientCore/Chat/ChatLog.hpp>

#include <algorithm>
#include <ranges>
#include <utility>

namespace vw::client {

void ChatLog::take(const chat::Message& message) {
    const auto found = conversations_.find(message.audience);
    // The server sends again what it does not know to have arrived.
    if (found != conversations_.end() &&
        std::ranges::any_of(found->second.entries,
                            [&](const Entry& entry) { return entry.line.id == message.id; })) {
        return;
    }
    add(message.audience, {.draft = 0,
                           .line = {.number = 0,
                                    .id = message.id,
                                    .from = message.from,
                                    .name = message.name,
                                    .sent_at_ms = message.sent_at_ms,
                                    .text = message.text,
                                    .refusal = {}},
                           .is_unread = true});
}

void ChatLog::write(std::uint64_t draft, const chat::Audience& audience, const std::string& text) {
    ChatLine line;
    line.text = text;
    add(audience, {.draft = draft, .line = std::move(line), .is_unread = false});
}

void ChatLog::add(const chat::Audience& audience, Entry entry) {
    auto& conversation = conversations_[audience];
    entry.line.number = conversation.changed = ++changes_;
    conversation.entries.push_back(std::move(entry));
    if (conversation.entries.size() > kMostLines) {
        conversation.entries.pop_front();
    }
}

void ChatLog::answered(std::uint64_t draft, const packets::VWChatAnswerPacket& answer) {
    for (auto& conversation : conversations_ | std::views::values) {
        const auto found = std::ranges::find(conversation.entries, draft, &Entry::draft);
        if (found != conversation.entries.end()) {
            found->line.id = answer.message();
            found->line.sent_at_ms = answer.sent_at_ms();
            found->line.refusal = answer.refusal();
            return;
        }
    }
}

std::vector<ChatLine> ChatLog::lines(const chat::Audience& audience) const {
    std::vector<ChatLine> all;
    const auto found = conversations_.find(audience);
    if (found != conversations_.end()) {
        for (const auto& entry : found->second.entries) {
            if (is_shown(entry.line)) {
                all.push_back(entry.line);
            }
        }
    }
    return all;
}

std::vector<chat::Audience> ChatLog::conversations() const {
    std::vector<std::pair<std::uint64_t, chat::Audience>> all;
    for (const auto& [audience, conversation] : conversations_) {
        all.emplace_back(conversation.changed, audience);
    }
    std::ranges::sort(all, std::greater{}, &std::pair<std::uint64_t, chat::Audience>::first);
    std::vector<chat::Audience> audiences;
    for (const auto& [changed, audience] : all) {
        audiences.push_back(audience);
    }
    return audiences;
}

std::size_t ChatLog::unread(const chat::Audience& audience) const {
    const auto found = conversations_.find(audience);
    return found == conversations_.end()
               ? 0
               : static_cast<std::size_t>(
                     std::ranges::count_if(found->second.entries, [&](const Entry& entry) {
                         return entry.is_unread && is_shown(entry.line);
                     }));
}

std::size_t ChatLog::unread() const {
    std::size_t all = 0;
    for (const auto& audience : conversations_ | std::views::keys) {
        all += unread(audience);
    }
    return all;
}

void ChatLog::read(const chat::Audience& audience) {
    const auto found = conversations_.find(audience);
    if (found != conversations_.end()) {
        for (auto& entry : found->second.entries) {
            entry.is_unread = false;
        }
    }
}

void ChatLog::mute(std::set<PersonId> people) { muted_ = std::move(people); }

}  // namespace vw::client
