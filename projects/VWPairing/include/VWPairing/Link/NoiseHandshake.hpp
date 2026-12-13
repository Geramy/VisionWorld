#pragma once

#include <VWPairing/Crypto/KeyMaker.hpp>
#include <VWPairing/Link/SealedLink.hpp>

#include <optional>
#include <string_view>

namespace vw::pairing {

/// Noise_NNpsk0_25519_ChaChaPoly_SHA256, unchanged from revision 34 of the Noise Protocol
/// Framework, so that the published examples can check it. The app uses Handshake.
template <typename Crypto>
class NoiseHandshake {
public:
    static constexpr std::string_view kProtocol = "Noise_NNpsk0_25519_ChaChaPoly_SHA256";
    static constexpr std::size_t kTagBytes = 16;

    /// `crypto` must outlive this.
    NoiseHandshake(const ICrypto<Crypto>& crypto, const Bytes32& pair_key, View prologue, const KeyPair& keys)
        : crypto_(crypto), pair_key_(pair_key), own_(keys) {
        hash_ = chain_ = crypto_.sha256(view_of(kProtocol));
        mix_hash(prologue);
    }

    /// -> psk, e
    [[nodiscard]] Bytes write_first(View text) {
        mix_pair_key();
        mix_open(own_.open);
        return join(own_.open, seal(text));
    }
    /// The text in it. Empty when whoever wrote it has not this key.
    [[nodiscard]] std::optional<Bytes> read_first(View message) {
        mix_pair_key();
        return hear_open(message) ? open(message.subspan(kKeyBytes)) : std::nullopt;
    }

    /// <- e, ee
    [[nodiscard]] std::optional<Bytes> write_second(View text) {
        mix_open(own_.open);
        return agree() ? std::optional{join(own_.open, seal(text))} : std::nullopt;
    }
    [[nodiscard]] std::optional<Bytes> read_second(View message) {
        return hear_open(message) && agree() ? open(message.subspan(kKeyBytes)) : std::nullopt;
    }

    /// Once both messages are through.
    [[nodiscard]] SealedLink<Crypto> make_link(bool is_first) const {
        const auto keys = keys_.template expand<2>(keys_.extract(chain_, {}), {});
        return {crypto_, keys[is_first ? 0 : 1], keys[is_first ? 1 : 0]};
    }

private:
    static constexpr std::size_t kKeyBytes = 32;

    [[nodiscard]] bool hear_open(View message) {
        if (message.size() < kKeyBytes + kTagBytes) {
            return false;
        }
        other_ = bytes_at(message, 0);
        mix_open(other_);
        return true;
    }

    void mix_hash(View data) { hash_ = crypto_.sha256(join(hash_, data)); }
    void mix_key(View data) {
        const auto keys = keys_.template expand<2>(keys_.extract(chain_, data), {});
        chain_ = keys[0];
        key_ = keys[1];
    }
    void mix_pair_key() {
        const auto keys = keys_.template expand<3>(keys_.extract(chain_, pair_key_), {});
        chain_ = keys[0];
        mix_hash(keys[1]);
        key_ = keys[2];
    }
    void mix_open(const Bytes32& open) {
        mix_hash(open);
        mix_key(open);
    }
    [[nodiscard]] bool agree() {
        const auto shared = crypto_.agree(own_.secret, other_);
        if (shared) {
            mix_key(*shared);
        }
        return shared.has_value();
    }

    /// Each key seals one message here, so the number is always 0.
    [[nodiscard]] Bytes seal(View text) {
        auto sealed = crypto_.seal(key_, 0, hash_, text);
        mix_hash(sealed);
        return sealed;
    }
    [[nodiscard]] std::optional<Bytes> open(View sealed) {
        auto text = crypto_.open(key_, 0, hash_, sealed);
        mix_hash(sealed);
        return text;
    }

    const ICrypto<Crypto>& crypto_;
    KeyMaker<Crypto> keys_{crypto_};
    Bytes32 pair_key_;
    KeyPair own_;
    Bytes32 other_{};
    Bytes32 hash_{};
    Bytes32 chain_{};
    Bytes32 key_{};
};

}  // namespace vw::pairing
