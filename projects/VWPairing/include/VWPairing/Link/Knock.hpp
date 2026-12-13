#pragma once

#include <VWPairing/Crypto/Join.hpp>

#include <optional>
#include <utility>

namespace vw::pairing {

/// The first message of a connection says what the phone wants of the glasses.
struct Knock {
    enum class Purpose : std::uint8_t { Pair = 1, Link = 2 };

    /// Nobody may send more before the glasses know who they are.
    static constexpr std::size_t kLongest = 256;

    [[nodiscard]] static Bytes make(Purpose purpose, View message) {
        return join(std::array<std::uint8_t, 1>{static_cast<std::uint8_t>(purpose)}, message);
    }
    [[nodiscard]] static std::optional<std::pair<Purpose, View>> read(View knock) {
        if (knock.empty() || (knock[0] != static_cast<std::uint8_t>(Purpose::Pair) &&
                              knock[0] != static_cast<std::uint8_t>(Purpose::Link))) {
            return std::nullopt;
        }
        return std::pair{static_cast<Purpose>(knock[0]), knock.subspan(1)};
    }
};

}  // namespace vw::pairing
