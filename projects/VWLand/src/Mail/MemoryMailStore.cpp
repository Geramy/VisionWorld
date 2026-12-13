#include <VWLand/Mail/MemoryMailStore.hpp>

#include <utility>
#include <variant>

namespace vw::land {

MemoryMailStore::Keeping MemoryMailStore::do_keep(const Letter& letter) {
    auto result = Keeping::Kept;
    for (const auto reader : letter.readers) {
        auto& all = waiting_[reader];
        if (all.size() < kMostWaiting) {
            all.push_back({{.message = letter.message, .is_notice = false},
                           letter.message.sent_at_ms});
        } else if (letter.readers.size() == 1) {
            result = Keeping::Full;
        }
    }
    return result;
}

bool MemoryMailStore::do_forget(PersonId reader, MessageId message) {
    const auto found = waiting_.find(reader);
    if (found != waiting_.end()) {
        std::erase_if(found->second,
                      [&](const Waiting& one) { return one.mail.message.id == message; });
        if (found->second.empty()) {
            waiting_.erase(found);
        }
    }
    return true;
}

std::optional<std::vector<Mail>> MemoryMailStore::do_waiting_for(PersonId reader) const {
    std::vector<Mail> all;
    if (const auto found = waiting_.find(reader); found != waiting_.end()) {
        for (const auto& one : found->second) {
            all.push_back(one.mail);
        }
    }
    return all;
}

bool MemoryMailStore::do_file(const FiledReport& filed) {
    reports_.push_back(filed);
    return true;
}

bool MemoryMailStore::do_forget_all_of(PersonId person) {
    waiting_.erase(person);
    for (auto& [reader, all] : waiting_) {
        std::erase_if(all, [&](const Waiting& one) {
            return one.mail.message.from == person ||
                   one.mail.message.audience == chat::Audience{person};
        });
    }
    std::erase_if(reports_, [&](const FiledReport& filed) { return filed.reporter == person; });
    return true;
}

bool MemoryMailStore::do_expire(std::int64_t sent_before_ms, std::int64_t now_ms) {
    std::vector<std::pair<PersonId, Waiting>> notices;
    for (auto& [reader, all] : waiting_) {
        std::erase_if(all, [&](const Waiting& one) {
            if (one.since_ms >= sent_before_ms) {
                return false;
            }
            const auto& lost = one.mail.message;
            if (!one.mail.is_notice && std::holds_alternative<PersonId>(lost.audience)) {
                notices.push_back({lost.from,
                                   {{.message = {.id = lost.id,
                                                 .audience = reader,
                                                 .from = lost.from,
                                                 .name = {},
                                                 .sent_at_ms = lost.sent_at_ms,
                                                 .text = {}},
                                     .is_notice = true},
                                    now_ms}});
            }
            return true;
        });
    }
    for (auto& [writer, notice] : notices) {
        waiting_[writer].push_back(std::move(notice));
    }
    std::erase_if(waiting_, [](const auto& entry) { return entry.second.empty(); });
    const std::chrono::milliseconds kept = kReportsKept;
    std::erase_if(reports_, [&](const FiledReport& filed) {
        return filed.made_at_ms < now_ms - kept.count();
    });
    return true;
}

}  // namespace vw::land
