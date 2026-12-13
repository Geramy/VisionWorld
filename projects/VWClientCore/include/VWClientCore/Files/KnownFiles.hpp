#pragma once

#include <VWShared/Packets/Files/VWFileAnswerPacket.hpp>
#include <VWShared/Packets/Files/VWFilePiecePacket.hpp>

#include <utility>
#include <vector>

namespace vw::client {

/// What the server said about files since it was last asked.
class KnownFiles {
public:
    void operator()(const packets::VWFileAnswerPacket& packet) { answers_.push_back(packet); }
    void operator()(const packets::VWFilePiecePacket& packet) { pieces_.push_back(packet); }

    [[nodiscard]] auto take_answers() { return std::exchange(answers_, {}); }
    [[nodiscard]] auto take_pieces() { return std::exchange(pieces_, {}); }

private:
    std::vector<packets::VWFileAnswerPacket> answers_;
    std::vector<packets::VWFilePiecePacket> pieces_;
};

}  // namespace vw::client
