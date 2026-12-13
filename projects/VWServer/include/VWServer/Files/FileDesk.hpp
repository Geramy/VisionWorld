#pragma once

#include <VWServer/Files/FileRules.hpp>
#include <VWServer/Files/FileSeeker.hpp>
#include <VWServer/Files/FileSender.hpp>
#include <VWServer/Files/FileThread.hpp>
#include <VWServer/Files/FileVisitor.hpp>
#include <VWServer/Files/NeededFiles.hpp>
#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Files/VWFileAnswerPacket.hpp>
#include <VWShared/Packets/Files/VWFileOfferPacket.hpp>
#include <VWShared/Packets/Files/VWFilePiecePacket.hpp>
#include <VWShared/Packets/Files/VWFileQuestionPacket.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <utility>

namespace vw::server {

/// Takes the files that people import, and gives them to everyone who comes near. Whoever
/// knows the name of a file may have it.
template <typename Shelf>
class FileDesk {
public:
    FileDesk(std::shared_ptr<Shelf> shelf, const FileRules& rules)
        : rules_(rules), sender_(rules), shelf_(shelf), thread_(std::move(shelf)) {}

    template <typename Transport>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const packets::VWFileOfferPacket& offer, const land::LandBooks& books) {
        auto& visitor = visitors_[from.peer()];
        visitor.person = from.person();
        // What was not finished is not wanted any more.
        stop_arriving(visitor);
        if (begins_to_settle(visitor, offer, books)) {
            return;
        }
        const auto state = state_of(visitor, offer, books);
        if (state == State::Wanted) {
            visitor.arriving.emplace(files::IncomingFile{offer.hash(), offer.size()}, kind_of(offer));
        }
        transport.send(from.peer(), Answer{offer.hash(), state});
    }

    template <typename Transport>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const packets::VWFilePiecePacket& piece, const land::LandBooks&) {
        auto& visitor = visitors_[from.peer()];
        if (!visitor.arriving || visitor.arriving->file.hash() != piece.hash()) {
            return;
        }
        auto& file = visitor.arriving->file;
        if (!file.add(piece.from(), piece.bytes())) {
            stop_arriving(visitor);
            transport.send(from.peer(), Answer{piece.hash(), State::Wrong});
            return;
        }
        arriving_bytes_ += piece.bytes().size();
        seeker_.is_coming(piece.hash(), now_);
        if (file.is_complete()) {
            visitor.settling.insert(piece.hash());
            thread_.add(KeepFile{std::move(file), visitor.arriving->kind, seeker_.sought(piece.hash()).has_value()});
            visitor.arriving.reset();
        }
    }

    template <typename Transport>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const packets::VWFileQuestionPacket& question, const land::LandBooks&) {
        sender_.hear(transport, from.peer(), question);
    }

    /// Something was stored, and `books` have it. Nothing in `changes` when it could not be.
    template <typename Transport>
    void note(net::ITransport<Transport>& transport, const std::optional<land::LandChanges>& changes,
              const land::LandBooks& books) {
        if (!changes) {
            std::ranges::for_each(std::exchange(recording_, {}),
                                  [&](const auto& file) { settle(transport, file, State::Busy); });
            return;
        }
        if (!changes->models.put.empty() || !changes->models.gone.empty()) {
            needed_.models_changed();
        }
        for (const auto& model : changes->models.put) {
            if (model.is_taken_away) {
                RemoveFiles gone{needed_.only_of(model, books)};
                std::ranges::for_each(gone.files, [&](const auto& file) { sender_.forget(file); });
                thread_.add(std::move(gone));
            }
            if (recording_.erase(model.key()) > 0) {
                settle(transport, model.key(), State::Kept);
            }
        }
    }

    /// Removes what `books` do not name and what nobody brought lately.
    void sweep(const land::LandBooks& books) {
        const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
        thread_.add(SweepFiles{land::ModelUse{books}.files(), now - rules_.orphans_for});
    }

    void left(PeerId peer) {
        sender_.left(peer);
        if (const auto found = visitors_.find(peer); found != visitors_.end()) {
            stop_arriving(found->second);
            visitors_.erase(found);
        }
    }

    /// One step of the world. `office` writes down what is imported:
    ///   std::optional<land::Refusal> import_model(PersonId by, const things::ModelFacts& facts,
    ///                                            const land::ModelRules& rules);
    /// `sessions` has everyone inside under their peer.
    template <typename Transport, typename Office>
    void step(net::ITransport<Transport>& transport, Office& office, const auto& sessions, TimePoint now) {
        now_ = now;
        for (const auto& news : thread_.take_news()) {
            std::visit([&](const auto& one) { take_news(transport, one, office); }, news);
        }
        for (const auto& file : sender_.step(transport)) {
            thread_.add(file);
        }
        for (const auto& [file, peer] : sender_.take_given()) {
            seeker_.has(file, peer);
        }
        seeker_.step(transport, sessions, now);
    }

private:
    using Answer = packets::VWFileAnswerPacket;
    using State = files::FileState;

    /// True when the answer comes later.
    [[nodiscard]] bool begins_to_settle(FileVisitor& visitor, const packets::VWFileOfferPacket& offer,
                                        const land::LandBooks& books) {
        if (visitor.settling.contains(offer.hash())) {
            return true;
        }
        if (offer.kind() != files::FileKind::Model || visitor.person == PersonId{} ||
            !shelf_->size(offer.hash()) || books.models.contains(offer.hash())) {
            return false;
        }
        visitor.settling.insert(offer.hash());
        thread_.add(CheckModel{offer.hash()});
        return true;
    }

    [[nodiscard]] State state_of(const FileVisitor& visitor, const packets::VWFileOfferPacket& offer,
                                 const land::LandBooks& books) const {
        const auto* model = books.models.find(offer.hash());
        if (model != nullptr && model->is_taken_away) {
            return State::TakenAway;
        }
        if (shelf_->size(offer.hash()) && !seeker_.sought(offer.hash())) {
            return State::Kept;
        }
        if (offer.size() == 0 || offer.size() > rules_.max_bytes(kind_of(offer))) {
            return State::TooLarge;
        }
        if (visitor.person == PersonId{}) {
            return State::TooMuch;
        }
        return arriving_bytes_ + offer.size() > rules_.max_arriving_bytes ? State::Busy : State::Wanted;
    }

    /// Whoever brings what was sought does not know what it is.
    [[nodiscard]] files::FileKind kind_of(const packets::VWFileOfferPacket& offer) const {
        return seeker_.sought(offer.hash()).value_or(offer.kind());
    }

    void stop_arriving(FileVisitor& visitor) {
        if (visitor.arriving) {
            arriving_bytes_ -= visitor.arriving->file.arrived();
            visitor.arriving.reset();
        }
    }

    template <typename Transport>
    void settle(net::ITransport<Transport>& transport, const files::FileHash& file, State state) {
        for (auto& [peer, visitor] : visitors_) {
            if (visitor.settling.erase(file) > 0) {
                transport.send(peer, Answer{file, state});
            }
        }
    }

    /// A model is kept once it is written down who imported it.
    template <typename Transport>
    void take_news(net::ITransport<Transport>& transport, const FileSettled& settled, auto& office) {
        arriving_bytes_ -= settled.size;
        const auto& file = settled.hash;
        if (settled.state == State::Kept) {
            seeker_.found(file);
        }
        if (settled.state != State::Kept || !settled.model || office.books().models.contains(file)) {
            settle(transport, file, settled.state);
            return;
        }
        const auto importer = std::ranges::find_if(visitors_, [&](const auto& one) {
            return one.second.settling.contains(file);
        });
        if (importer == visitors_.end() || recording_.contains(file)) {
            return;
        }
        const auto refusal = office.import_model(importer->second.person, *settled.model, rules_.models);
        if (!refusal) {
            recording_.insert(file);
            return;
        }
        settle(transport, file,
               *refusal == land::Refusal::ImportedEnough ? State::TooMuch
               : *refusal == land::Refusal::TakenAway    ? State::TakenAway
                                                         : State::Busy);
    }

    template <typename Transport>
    void take_news(net::ITransport<Transport>& transport, const FileWasRead& read, auto& office) {
        const auto kind = read.content ? std::nullopt : needed_.kind_of(read.hash, office.books());
        if (kind) {
            seeker_.seek(read.hash, *kind, now_);
        }
        sender_.take(transport, read, seeker_.sought(read.hash) ? State::Sought : State::Unknown);
    }

    template <typename Transport>
    void take_news(net::ITransport<Transport>&, const FilesRemoved&, auto&) {}

    FileRules rules_;
    FileSender sender_;
    FileSeeker seeker_;
    NeededFiles needed_;
    /// Of the last step.
    TimePoint now_{};
    /// Are checked, and wait to be written down.
    std::set<files::FileHash> recording_;
    std::uint64_t arriving_bytes_ = 0;
    std::map<PeerId, FileVisitor> visitors_;
    std::shared_ptr<Shelf> shelf_;
    FileThread<Shelf> thread_;
};

}  // namespace vw::server
