#pragma once

#include <VWPairing/Crypto/Join.hpp>

#include <optional>

namespace vw::pairing {

/// The messages of one exchange, in the order in which they go. Each begins with its number
/// and has one length only.
enum class ExchangeStep : std::uint8_t {
    PhoneBegins = 1,
    GlassesPromise = 2,
    PhoneNonce = 3,
    GlassesNonce = 4,
    PhoneProof = 5,
    GlassesProof = 6
};

struct ExchangeMessage {
    static constexpr std::size_t kLongest = 1 + 2 * 32;

    template <typename... Parts>
    [[nodiscard]] static Bytes make(ExchangeStep step, const Parts&... parts) {
        const std::array<std::uint8_t, 1> first{static_cast<std::uint8_t>(step)};
        return join(first, parts...);
    }

    /// What follows the number. Empty when it is another step or has another length.
    [[nodiscard]] static std::optional<View> read(View message, ExchangeStep step, std::size_t length) {
        if (message.size() != 1 + length || message[0] != static_cast<std::uint8_t>(step)) {
            return std::nullopt;
        }
        return message.subspan(1);
    }
};

}  // namespace vw::pairing
