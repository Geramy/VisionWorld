#pragma once

#include <VWPairing/Link/NoiseHandshake.hpp>

#include <utility>

namespace vw::pairing {

/// How every connection of a pair begins. Each has fresh keys, so that nobody can read an old
/// one who finds the pair's key later. The phone begins and the glasses answer.
///
/// Neither message carries anything else: a repeated first message cannot be told from a new
/// one. For the same reason the glasses count the phone as connected, or change anything,
/// only once SealedLink::has_heard().
template <typename Crypto>
class Handshake {
public:
    static constexpr std::size_t kMessageBytes = 32 + NoiseHandshake<Crypto>::kTagBytes;

    /// `crypto` must outlive this.
    Handshake(const ICrypto<Crypto>& crypto, const Bytes32& pair_key)
        : noise_(crypto, pair_key, view_of("Vision World link 1"), crypto.make_keys()) {}

    /// The phone's message.
    [[nodiscard]] Bytes begin() { return noise_.write_first({}); }

    struct Answer {
        Bytes message;
        SealedLink<Crypto> link;
    };
    /// What the glasses say to it. Empty when whoever sent it is not the phone of this pair.
    [[nodiscard]] std::optional<Answer> answer(View first) {
        if (first.size() != kMessageBytes || !noise_.read_first(first)) {
            return std::nullopt;
        }
        auto message = noise_.write_second({});
        return message ? std::optional{Answer{std::move(*message), noise_.make_link(false)}}
                       : std::nullopt;
    }

    /// The phone has the answer. Empty when it is not from the glasses of this pair.
    [[nodiscard]] std::optional<SealedLink<Crypto>> finish(View second) {
        if (second.size() != kMessageBytes || !noise_.read_second(second)) {
            return std::nullopt;
        }
        return noise_.make_link(true);
    }

private:
    NoiseHandshake<Crypto> noise_;
};

}  // namespace vw::pairing
