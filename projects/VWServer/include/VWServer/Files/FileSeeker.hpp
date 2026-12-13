#pragma once

#include <VWFiles/Shelf/FileName.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Files/FileKind.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Files/VWFileQuestionPacket.hpp>

#include <algorithm>
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <utility>

namespace vw::server {

/// Asks the devices of those inside for files that the world has lost or cannot reach: first
/// who was given it lately, then more and more of the others. Whoever has it offers it like
/// something new, so it is checked like that too, and nobody learns who had it.
class FileSeeker {
public:
    /// A file that everyone may have. Whoever waits for it asks again every now and then.
    void seek(const files::FileHash& hash, files::FileKind kind, TimePoint now);
    /// Empty when nobody seeks it, or nobody inside has it.
    [[nodiscard]] std::optional<files::FileKind> sought(const files::FileHash& hash) const;

    /// This player was given it, or brought it.
    void has(const files::FileHash& hash, PeerId peer);
    /// A part of it came, so nobody else is asked.
    void is_coming(const files::FileHash& hash, TimePoint now);
    void found(const files::FileHash& hash) { searches_.erase(hash); }

    /// `sessions` has everyone inside under their peer.
    template <typename Transport>
    void step(net::ITransport<Transport>& transport, const auto& sessions, TimePoint now) {
        std::erase_if(searches_, [&](const auto& one) { return now >= one.second.ends_at; });
        for (auto& [hash, search] : searches_) {
            if (now < search.next_at || search.is_over) {
                continue;
            }
            search.next_at = now + kPause;
            const auto ask = [&transport, &wanted = hash, &asked_before = search.asked](PeerId peer) {
                return asked_before.insert(peer).second &&
                       transport.send(peer, packets::VWFileQuestionPacket{wanted, 0});
            };
            auto asked = std::ranges::count_if(std::exchange(holders_[hash], {}), ask);
            if (asked == 0) {
                for (auto one = sessions.begin(); one != sessions.end() && asked < search.most; ++one) {
                    asked += ask(one->first) ? 1 : 0;
                }
                search.most *= 2;
            }
            if (asked == 0 && std::exchange(search.are_all_asked, true)) {
                search.is_over = true;
                search.ends_at = now + kBeforeNextSearch;
            } else if (asked == 0) {
                search.next_at = now + kSilence;
            }
        }
    }

private:
    struct Search {
        files::FileKind kind{};
        TimePoint next_at{};
        TimePoint ends_at = TimePoint::max();
        /// How many are asked at once.
        std::ptrdiff_t most = 8;
        std::set<PeerId> asked{};
        bool are_all_asked = false;
        /// Nobody has it.
        bool is_over = false;
    };

    static constexpr std::chrono::milliseconds kPause{500};
    /// Without another part of it.
    static constexpr std::chrono::seconds kSilence{5};
    static constexpr std::chrono::seconds kBeforeNextSearch{30};
    static constexpr std::size_t kHoldersOfOne = 4;

    std::map<files::FileHash, Search> searches_;
    std::map<files::FileHash, std::deque<PeerId>> holders_;
};

}  // namespace vw::server
