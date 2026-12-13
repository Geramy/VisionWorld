#pragma once

#include <VWClientCore/Files/FileLink.hpp>
#include <VWClientCore/World/WorldClient.hpp>
#include <VWFiles/Arrival/IncomingFile.hpp>
#include <VWShared/Packets/Files/VWFileOfferPacket.hpp>
#include <VWShared/Packets/Files/VWFileQuestionPacket.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

namespace vw::client {

/// The network thread's end of a `FileLink`, for one visit. One file goes out and one comes in
/// at a time.
class FileErrand {
public:
    /// Nothing is added while this much waits, so that moves and words never wait long behind
    /// a file.
    static constexpr std::size_t kMaxUnsentBytes = std::size_t{32} * 1024;

    /// `link` must outlive this.
    explicit FileErrand(FileLink& link) : link_(link) {}

    /// Call it after the client has received.
    template <typename Transport>
    void run(WorldClient<Transport>& client) {
        if (!client.is_joined()) {
            return;
        }
        for (const auto& answer : client.known().files.take_answers()) {
            hear(answer);
        }
        for (const auto& piece : client.known().files.take_pieces()) {
            hear(piece);
        }
        for (const auto& question : client.known().files.take_questions()) {
            link_.ask(question.hash());
        }
        send(client);
        fetch(client);
    }

private:
    using Answer = packets::VWFileAnswerPacket;
    using Piece = packets::VWFilePiecePacket;

    struct Outgoing {
        FileLink::Sending file;
        bool is_wanted = false;
        std::uint32_t sent = 0;
    };

    void hear(const Answer& answer) {
        const bool is_sought = answer.state() == files::FileState::Sought;
        if (incoming_ && incoming_->hash() == answer.hash() &&
            (is_sought || answer.state() == files::FileState::Unknown)) {
            link_.settle({answer.hash(), nullptr, is_sought});
            incoming_.reset();
        } else if (outgoing_ && outgoing_->file.hash == answer.hash()) {
            if (answer.state() == files::FileState::Wanted) {
                outgoing_->is_wanted = true;
                outgoing_->sent = answer.from();
            } else {
                link_.note(answer.hash(), {.sent = outgoing_->sent, .end = answer.state()});
                outgoing_.reset();
            }
        }
    }

    void hear(const Piece& piece) {
        if (!incoming_ || incoming_->hash() != piece.hash()) {
            return;
        }
        const auto hash = piece.hash();
        const auto fits = incoming_->add(piece.from(), piece.bytes());
        if (fits && !incoming_->is_complete()) {
            return;
        }
        auto content = fits ? (*std::exchange(incoming_, std::nullopt)).take() : std::nullopt;
        incoming_.reset();
        link_.settle({hash, content ? std::make_shared<const ByteBuffer>(*std::move(content)) : nullptr});
    }

    template <typename Transport>
    void send(WorldClient<Transport>& client) {
        const auto next = link_.next_to_send();
        if (!next) {
            outgoing_.reset();
            return;
        }
        // The one before may have been forgotten on its way.
        if (!outgoing_ || outgoing_->file.hash != next->hash) {
            outgoing_.emplace(Outgoing{.file = *next});
            client.tell(packets::VWFileOfferPacket{
                next->hash, static_cast<std::uint32_t>(next->content->size()), next->kind});
        }
        auto& [file, is_wanted, sent] = *outgoing_;
        while (is_wanted && sent < file.content->size() && client.unsent_bytes() < kMaxUnsentBytes) {
            const auto piece = Piece::of(file.hash, *file.content, sent);
            client.tell(piece);
            sent += static_cast<std::uint32_t>(piece.bytes().size());
            link_.note(file.hash, {.sent = sent, .end = {}});
        }
    }

    template <typename Transport>
    void fetch(WorldClient<Transport>& client) {
        if (const auto next = incoming_ ? std::nullopt : link_.next_to_fetch()) {
            incoming_.emplace(next->hash, next->size);
            client.tell(packets::VWFileQuestionPacket{next->hash, 0});
        }
    }

    FileLink& link_;
    std::optional<Outgoing> outgoing_;
    std::optional<files::IncomingFile> incoming_;
};

}  // namespace vw::client
