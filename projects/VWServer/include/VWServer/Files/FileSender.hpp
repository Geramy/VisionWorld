#pragma once

#include <VWServer/Files/FileErrands.hpp>
#include <VWServer/Files/FileRules.hpp>
#include <VWServer/Files/ReadyFiles.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Files/VWFileAnswerPacket.hpp>
#include <VWShared/Packets/Files/VWFilePiecePacket.hpp>
#include <VWShared/Packets/Files/VWFileQuestionPacket.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace vw::server {

/// Gives files to everyone who asks, to each player one after the other and only as fast as
/// their line takes them.
class FileSender {
public:
    explicit FileSender(const FileRules& rules)
        : ready_(rules.ready_bytes), max_unsent_bytes_(rules.max_unsent_bytes) {}

    template <typename Transport>
    void hear(net::ITransport<Transport>& transport, PeerId from,
              const packets::VWFileQuestionPacket& question) {
        auto& wanted = wanted_[from];
        if (wanted.size() < kMostWanted) {
            wanted.push_back({question.hash(), question.from()});
        } else {
            transport.send(from, packets::VWFileAnswerPacket{question.hash(), files::FileState::Busy});
        }
    }

    template <typename Transport>
    void take(net::ITransport<Transport>& transport, const FileWasRead& read,
              files::FileState without = files::FileState::Unknown) {
        reading_.erase(read.hash);
        if (read.content) {
            ready_.add(read.hash, read.content);
            return;
        }
        for (auto& [peer, wanted] : wanted_) {
            if (std::erase_if(wanted, [&](const auto& one) { return one.hash == read.hash; }) > 0) {
                transport.send(peer, packets::VWFileAnswerPacket{read.hash, without});
            }
        }
    }

    /// Sends as much as the lines take now, one piece to each player in turn, and returns what
    /// has to be read from the disk first.
    template <typename Transport>
    [[nodiscard]] std::vector<ReadFile> step(net::ITransport<Transport>& transport) {
        std::vector<ReadFile> missing;
        const auto end = std::chrono::steady_clock::now() + kMostTime;
        auto goes_on = true;
        while (std::exchange(goes_on, false) && std::chrono::steady_clock::now() < end) {
            for (auto& [peer, wanted] : wanted_) {
                if (!wanted.empty() && transport.unsent_bytes(peer) < max_unsent_bytes_) {
                    goes_on |= give_piece(transport, peer, wanted, missing);
                }
            }
        }
        return missing;
    }

    /// Who has got which file since the last call.
    [[nodiscard]] auto take_given() { return std::exchange(given_, {}); }

    void left(PeerId peer) { wanted_.erase(peer); }
    void forget(const files::FileHash& file) { ready_.remove(file); }

private:
    struct Wanted {
        files::FileHash hash;
        std::uint32_t from;
    };

    /// False when the file has to be read first.
    template <typename Transport>
    [[nodiscard]] bool give_piece(net::ITransport<Transport>& transport, PeerId peer,
                                  std::deque<Wanted>& wanted, std::vector<ReadFile>& missing) {
        auto& next = wanted.front();
        const auto content = ready_.find(next.hash);
        if (!content) {
            if (reading_.insert(next.hash).second) {
                missing.push_back({next.hash});
            }
            return false;
        }
        if (next.from < content->size()) {
            const auto piece = packets::VWFilePiecePacket::of(next.hash, *content, next.from);
            next.from += static_cast<std::uint32_t>(piece.bytes().size());
            transport.send(peer, piece);
        }
        if (next.from >= content->size()) {
            given_.emplace_back(next.hash, peer);
            wanted.pop_front();
        }
        return true;
    }

    static constexpr std::size_t kMostWanted = 64;
    /// Of one step of the world, in which everybody's movements come first.
    static constexpr std::chrono::milliseconds kMostTime{4};

    ReadyFiles ready_;
    std::size_t max_unsent_bytes_;
    /// Are on their way from the disk.
    std::set<files::FileHash> reading_;
    std::map<PeerId, std::deque<Wanted>> wanted_;
    std::vector<std::pair<files::FileHash, PeerId>> given_;
};

}  // namespace vw::server
