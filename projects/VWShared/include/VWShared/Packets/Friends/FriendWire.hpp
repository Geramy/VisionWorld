#pragma once

#include <VWShared/Friends/Openness.hpp>

#include <cstdint>
#include <optional>

namespace vw::packets {

/// What friends may see, as it travels in packets.
struct FriendWire {
    static constexpr std::uint8_t kAsForAll = 255;

    [[nodiscard]] static std::uint8_t write(const std::optional<land::Openness>& openness) {
        return openness ? static_cast<std::uint8_t>(*openness) : kAsForAll;
    }
    [[nodiscard]] static bool is_valid(std::uint8_t written) {
        return written == kAsForAll || land::is_openness(written);
    }
    [[nodiscard]] static std::optional<land::Openness> read(std::uint8_t written) {
        return written == kAsForAll ? std::nullopt : std::optional{land::Openness{written}};
    }
};

}  // namespace vw::packets
