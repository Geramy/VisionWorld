#pragma once

#include <VWFiles/Shelf/MemoryShelf.hpp>
#include <VWScanCore/Pack/ModelFile.hpp>
#include <VWScanCore/Pack/PackMaker.hpp>
#include <VWServer/Files/FileDesk.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>
#include <VWShared/Packets/Core/PacketDispatcher.hpp>

#include "../../../VWScanCore/tests/Pack/TestPack.hpp"

#include <gtest/gtest.h>

#include <array>
#include <optional>
#include <thread>
#include <utility>

namespace vw::server {

using files::FileKind;
using files::FileState;
using namespace packets;

inline constexpr PeerId kServer{1};
inline constexpr PeerId kAnn{2};
inline constexpr PeerId kBob{3};

inline ByteBuffer page(int content) {
    return ByteBuffer(scan::ModelFile::page_bytes(128), static_cast<std::byte>(content));
}

/// Writes down at once what is imported.
struct TestOffice {
    [[nodiscard]] const land::LandBooks& books() const { return all; }
    std::optional<land::Refusal> import_model(PersonId by, const things::ModelFacts& facts,
                                              const land::ModelRules&) {
        if (refusal) {
            return refusal;
        }
        waiting.emplace();
        waiting->models.put.push_back({.form = facts.form, .pages = facts.pages, .importer = by});
        return std::nullopt;
    }

    land::LandBooks all;
    std::optional<land::LandChanges> waiting;
    std::optional<land::Refusal> refusal;
};

/// A model and the file of its only page.
struct TestModel {
    explicit TestModel(std::uint8_t color) {
        auto squares = scan::squares(1, 0.5F);
        auto pictures = scan::plain(1, 64);
        pictures[0].points[0][0] = color;
        const auto pack = scan::PackMaker::make(squares, pictures);
        EXPECT_EQ(pack.pages.size(), 1U);
        page = ByteBuffer(scan::ModelFile::page_bytes(pack.pages[0].sizes.front().width), std::byte{color});
        const std::vector<Sha256::Digest> names{Sha256::of(page)};
        file = scan::ModelFile::write(squares, pack, names);
    }

    ByteBuffer page;
    ByteBuffer file;
};

/// Ann and Bob at the desk for files, without the rest of a world.
class FileTown : public testing::Test {
protected:
    struct Heard {
        std::vector<VWFileAnswerPacket> answers;
        std::vector<VWFileQuestionPacket> questions;
        ByteBuffer file;
    };

    FileTown() {
        desk_.emplace(shelf_, rules_);
        ann_.set_person(PersonId{10});
        bob_.set_person(PersonId{11});
    }

    void offer(const PlayerSession& from, const ByteBuffer& file, FileKind kind = FileKind::Page) {
        desk_->hear(server_, from,
                    VWFileOfferPacket{Sha256::of(file), static_cast<std::uint32_t>(file.size()), kind}, office_.books());
    }
    void send(const PlayerSession& from, const ByteBuffer& file) {
        for (std::size_t at = 0; at < file.size(); at += VWFilePiecePacket::kMaxBytes) {
            desk_->hear(server_, from,
                        VWFilePiecePacket::of(Sha256::of(file), file, static_cast<std::uint32_t>(at)), office_.books());
        }
    }
    void ask(const PlayerSession& from, const ByteBuffer& file, std::uint32_t at = 0) {
        desk_->hear(server_, from, VWFileQuestionPacket{Sha256::of(file), at}, office_.books());
    }

    void step() {
        desk_->step(server_, office_, inside_, now_);
        if (const auto stored = std::exchange(office_.waiting, {})) {
            office_.all.apply(*stored);
            desk_->note(server_, stored, office_.all);
        }
    }
    /// Offers and sends it, as far as it is wanted.
    FileState bring(const PlayerSession& from, net::LoopbackTransport& player, const ByteBuffer& file,
                    FileKind kind) {
        offer(from, file, kind);
        const auto first = answer(player);
        if (first != FileState::Wanted) {
            return first;
        }
        send(from, file);
        return answer(player);
    }

    /// Steps the world until the player hears something, as the thread takes its time.
    Heard hear(net::LoopbackTransport& player) {
        Heard heard;
        for (int i = 0; i < 2'000 && heard.answers.empty() && heard.questions.empty() && heard.file.empty(); ++i) {
            step();
            player.poll([&](PeerId, Channel channel, ByteView frame) {
                PacketDispatcher<VWFileAnswerPacket, VWFilePiecePacket, VWFileQuestionPacket>::dispatch(
                    channel, frame, [&](const auto& packet) { take(heard, packet); });
            });
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        return heard;
    }
    FileState answer(net::LoopbackTransport& player) {
        const auto heard = hear(player);
        EXPECT_EQ(heard.answers.size(), 1U);
        return heard.answers.empty() ? FileState::Unknown : heard.answers.front().state();
    }

    TestOffice office_;
    /// Who is inside, under their peers.
    std::map<PeerId, int> inside_{{kAnn, 0}, {kBob, 0}};
    FileRules rules_;
    std::shared_ptr<files::MemoryShelf> shelf_ = std::make_shared<files::MemoryShelf>(100'000);
    std::optional<FileDesk<files::MemoryShelf>> desk_;
    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport to_ann_ = network_.attach(kAnn);
    net::LoopbackTransport to_bob_ = network_.attach(kBob);
    TimePoint now_{};
    PlayerSession ann_{PlayerId{1}, kAnn, "Ann", {}, now_};
    PlayerSession bob_{PlayerId{2}, kBob, "Bob", {}, now_};

private:
    static void take(Heard& heard, const VWFileAnswerPacket& packet) { heard.answers.push_back(packet); }
    static void take(Heard& heard, const VWFileQuestionPacket& packet) { heard.questions.push_back(packet); }
    static void take(Heard& heard, const VWFilePiecePacket& packet) {
        EXPECT_EQ(packet.from(), heard.file.size());
        heard.file.insert(heard.file.end(), packet.bytes().begin(), packet.bytes().end());
    }
};

}  // namespace vw::server
