#pragma once

#include <VWShared/Packets/Neighbours/VWNeighboursPacket.hpp>
#include <VWShared/Packets/Neighbours/VWPassOnPacket.hpp>

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace vw::client {

/// Whose devices the server has linked with this one, and what came from them by its way.
class KnownNeighbours {
public:
    void operator()(const packets::VWNeighboursPacket& packet) { news_ = packet.players(); }
    void operator()(const packets::VWPassOnPacket& packet) {
        if (frames_.size() < kMostWaiting) {
            frames_.push_back(packet);
        }
    }

    /// All neighbours, once after each change.
    [[nodiscard]] std::optional<std::vector<PlayerId>> take_news() {
        return std::exchange(news_, std::nullopt);
    }
    [[nodiscard]] std::vector<packets::VWPassOnPacket> take_frames() {
        return std::exchange(frames_, {});
    }

private:
    /// Nobody may ever take them.
    static constexpr std::size_t kMostWaiting = 256;

    std::optional<std::vector<PlayerId>> news_;
    std::vector<packets::VWPassOnPacket> frames_;
};

}  // namespace vw::client
