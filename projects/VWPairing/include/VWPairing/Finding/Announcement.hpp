#pragma once

#include <VWPairing/Crypto/Join.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>

namespace vw::pairing {

/// What glasses say on the local network while Vision World runs on them. A paired device
/// recognises them by it. To everybody else it is random, also from one time to the next, and
/// it does not tell whether or with how many devices they are paired.
///
/// It is only a hint. Who they are shows in the handshake.
class Announcement {
public:
    static constexpr std::size_t kMostPairs = 5;
    static constexpr std::size_t kPart = 8;
    static constexpr std::size_t kBytes = 1 + kPart * (1 + kMostPairs);
    /// After so many seconds the glasses say another one.
    static constexpr double kSecondsEach = 600.0;

    /// Empty when the glasses should say nothing: no device is paired and none could be now.
    /// `hints` are those of the pairs.
    template <typename Crypto>
    [[nodiscard]] static std::optional<Bytes> make(const ICrypto<Crypto>& crypto,
                                                   std::span<const Bytes32> hints,
                                                   bool is_page_open) {
        if (hints.empty() && !is_page_open) {
            return std::nullopt;
        }
        const auto random = crypto.random();
        const View salt = View{random}.first(kPart);
        std::array<std::array<std::uint8_t, kPart>, kMostPairs> entries;
        for (std::size_t i = 0; i < kMostPairs; ++i) {
            const auto entry = i < hints.size() ? crypto.hmac(hints[i], salt) : crypto.random();
            std::copy_n(entry.begin(), kPart, entries[i].begin());
        }
        // They look random, so this order tells nothing about which pair is which.
        std::ranges::sort(entries);
        auto said = join(std::array<std::uint8_t, 1>{is_page_open ? kOpen : kClosed}, salt);
        for (const auto& entry : entries) {
            said.insert(said.end(), entry.begin(), entry.end());
        }
        return said;
    }

    /// Whether it comes from the glasses of this pair.
    template <typename Crypto>
    [[nodiscard]] static bool is_from(const ICrypto<Crypto>& crypto, View said, const Bytes32& hint) {
        if (!is_one(said)) {
            return false;
        }
        const auto wanted = crypto.hmac(hint, said.subspan(1, kPart));
        bool is_there = false;
        for (std::size_t i = 0; i < kMostPairs; ++i) {
            is_there |= std::ranges::equal(said.subspan(1 + kPart * (1 + i), kPart),
                                           View{wanted}.first(kPart));
        }
        return is_there;
    }

    /// Whether somebody may pair with them now.
    [[nodiscard]] static bool is_page_open(View said) { return is_one(said) && said[0] == kOpen; }

private:
    static constexpr std::uint8_t kClosed = 0x10;
    static constexpr std::uint8_t kOpen = 0x11;

    [[nodiscard]] static bool is_one(View said) {
        return said.size() == kBytes && (said[0] == kClosed || said[0] == kOpen);
    }
};

}  // namespace vw::pairing
