#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>

#include <cstdint>
#include <optional>

namespace vw::pairing {

/// What both devices of a pair say to each other after the handshake. Messages are counted, so
/// one that was repeated, left out or swapped does not open, and then the connection ends.
template <typename Crypto>
class SealedLink {
public:
    static constexpr std::size_t kTagBytes = 16;

    SealedLink(const ICrypto<Crypto>& crypto, const Bytes32& out, const Bytes32& in)
        : crypto_(&crypto), out_(out), in_(in) {}

    [[nodiscard]] Bytes seal(View text) { return crypto_->seal(out_, sent_++, {}, text); }

    /// Empty when the connection has to end. Nothing opens after that.
    [[nodiscard]] std::optional<Bytes> open(View sealed) {
        if (is_broken_) {
            return std::nullopt;
        }
        auto text = crypto_->open(in_, heard_, {}, sealed);
        is_broken_ = !text;
        heard_ += text ? 1 : 0;
        return text;
    }

    /// Whether the other side has shown that it is there now. Before that its first message
    /// may be an old one.
    [[nodiscard]] bool has_heard() const { return heard_ > 0; }

private:
    const ICrypto<Crypto>* crypto_;
    Bytes32 out_;
    Bytes32 in_;
    std::uint64_t sent_ = 0;
    std::uint64_t heard_ = 0;
    bool is_broken_ = false;
};

}  // namespace vw::pairing
