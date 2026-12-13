#include <VWClientCore/Chat/ChatLog.hpp>

#include <VWShared/Text/RudeWords.hpp>

#include <algorithm>
#include <ranges>
#include <utility>
#include <variant>

namespace vw::client {

void ChatLog::take(const chat::Message& message) {
    // The server brings again what it does not know to have been read.
    if (const auto* known = find(message.audience, message.id)) {
        if (!known->is_unread) {
            read_.push_back(message.id);
        }
        return;
    }
    const auto is_to_player = !std::holds_alternative<chat::Nearby>(message.audience);
    if (is_to_player && is_muted(message.from)) {
        read_.push_back(message.id);
    }
    add(message.audience, {.draft = 0,
                           .line = {.number = 0,
                                    .id = message.id,
                                    .from = message.from,
                                    .name = message.name,
                                    .sent_at_ms = message.sent_at_ms,
                                    .text = message.text,
                                    .covered = RudeWords::covered(message.text),
                                    .seal = message.seal,
                                    .refusal = {},
                                    .is_lost = false},
                           .is_unread = true});
}

void ChatLog::take(const packets::VWChatLostPacket& lost) {
    read_.push_back(lost.message());
    auto* known = find(lost.audience(), lost.message());
    if (known == nullptr) {
        // The app was started again since, so the words are gone.
        ChatLine line;
        line.id = lost.message();
        line.sent_at_ms = lost.sent_at_ms();
        add(lost.audience(), {.draft = 0, .line = std::move(line), .is_unread = true});
        known = &conversations_[lost.audience()].entries.back();
    }
    known->line.is_lost = true;
}

ChatLog::Entry* ChatLog::find(const chat::Audience& audience, MessageId message) {
    const auto found = conversations_.find(audience);
    if (found == conversations_.end()) {
        return nullptr;
    }
    const auto entry = std::ranges::find_if(
        found->second.entries, [&](const Entry& one) { return one.line.id == message; });
    return entry == found->second.entries.end() ? nullptr : &*entry;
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
        all += std::holds_alternative<chat::Nearby>(audience) ? 0 : unread(audience);
    }
    return all;
}

chat::Report ChatLog::report_about(PersonId person, const chat::Audience& audience,
                                   chat::ReportReason reason) const {
    chat::Report report{person, reason, {}};
    const auto found = conversations_.find(audience);
    if (found == conversations_.end()) {
        return report;
    }
    for (const auto& entry : found->second.entries | std::views::reverse) {
        const auto& line = entry.line;
        if (line.from == person && report.messages.size() < chat::Report::kMostMessages) {
            report.messages.push_back({.id = line.id,
                                       .audience = audience,
                                       .from = person,
                                       .name = line.name,
                                       .sent_at_ms = line.sent_at_ms,
                                       .text = line.text,
                                       .seal = line.seal});
        }
    }
    std::ranges::reverse(report.messages);
    return report;
}

void ChatLog::read(const chat::Audience& audience) {
    const auto found = conversations_.find(audience);
    if (found != conversations_.end()) {
        for (auto& entry : found->second.entries) {
            if (entry.is_unread && entry.line.from &&
                !std::holds_alternative<chat::Nearby>(audience)) {
                read_.push_back(entry.line.id);
            }
            entry.is_unread = false;
        }
    }
}

void ChatLog::mute(std::set<PersonId> people) { muted_ = std::move(people); }

}  // namespace vw::client
