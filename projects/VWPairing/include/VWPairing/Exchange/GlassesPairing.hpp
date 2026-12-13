#pragma once

#include <VWPairing/Exchange/Agreement.hpp>
#include <VWPairing/Exchange/ExchangeEnd.hpp>
#include <VWPairing/Exchange/ExchangeLimit.hpp>
#include <VWPairing/Exchange/ExchangeMessage.hpp>

namespace vw::pairing {

/// The glasses' side of one exchange. They keep the pair only when the phone proved that the
/// person typed the right number AND the person said here that their phone told them so. With
/// one of both alone, somebody else could pass for the phone.
template <typename Crypto>
class GlassesPairing {
public:
    enum class State { Waiting, ShowingNumber, Over };

    /// Both must outlive this. `now` is in seconds.
    GlassesPairing(const ICrypto<Crypto>& crypto, ExchangeLimit& limit, double now)
        : crypto_(crypto), limit_(limit), ends_at_(now + kExchangeSeconds), keys_(crypto.make_keys()) {
        said_.glasses_open = keys_.open;
        said_.glasses_nonce = crypto.random();
    }

    /// What to send back, if anything. Anything unexpected ends the exchange.
    [[nodiscard]] std::optional<Bytes> hear(View message, double now) {
        if (is_over(now)) {
            return std::nullopt;
        }
        switch (next_) {
            case ExchangeStep::PhoneBegins:
                return hear_begin(message);
            case ExchangeStep::PhoneNonce:
                return hear_nonce(message);
            case ExchangeStep::PhoneProof:
                hear_proof(message);
                return std::nullopt;
            default:
                finish(ExchangeEnd::Meddled);
                return std::nullopt;
        }
    }

    /// For the person to compare, 6 digits. Only while the state says that it is shown.
    [[nodiscard]] std::uint32_t number() const { return agreement_->number(); }
    [[nodiscard]] DeviceKind phone_kind() const { return said_.phone_kind; }

    /// The person says whether their phone calls the number right. Closing the page is a no.
    /// Yes ends without a pair when the phone never did.
    [[nodiscard]] std::optional<Bytes> answer(bool is_right, double now) {
        if (is_over(now)) {
            return std::nullopt;
        }
        if (!is_right || !has_proof_) {
            finish(is_right ? ExchangeEnd::Meddled : ExchangeEnd::Declined);
            return std::nullopt;
        }
        finish(ExchangeEnd::Paired);
        return ExchangeMessage::make(ExchangeStep::GlassesProof, agreement_->glasses_proof());
    }

    /// The connection is gone.
    void lose() { finish(ExchangeEnd::Lost); }

    [[nodiscard]] bool is_over(double now) {
        if (state_ != State::Over && now >= ends_at_) {
            finish(ExchangeEnd::TooLate);
        }
        return state_ == State::Over;
    }
    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] ExchangeEnd end() const { return end_; }
    [[nodiscard]] std::optional<PairKeys> pair() const {
        return end_ == ExchangeEnd::Paired ? std::optional{agreement_->pair()} : std::nullopt;
    }

private:
    [[nodiscard]] static bool is_known(std::uint8_t kind) {
        return kind >= static_cast<std::uint8_t>(DeviceKind::Phone) &&
               kind <= static_cast<std::uint8_t>(DeviceKind::Computer);
    }

    [[nodiscard]] std::optional<Bytes> hear_begin(View message) {
        const auto body = ExchangeMessage::read(message, ExchangeStep::PhoneBegins, 2 + 32);
        if (!limit_.allows_one() || !body || (*body)[0] != Transcript::kVersion || !is_known((*body)[1]) ||
            bytes_at(*body, 2) == said_.glasses_open) {
            finish(ExchangeEnd::Meddled);
            return std::nullopt;
        }
        said_.phone_kind = static_cast<DeviceKind>((*body)[1]);
        said_.phone_open = bytes_at(*body, 2);
        said_.commitment = said_.make_commitment(crypto_);
        next_ = ExchangeStep::PhoneNonce;
        return ExchangeMessage::make(ExchangeStep::GlassesPromise, said_.glasses_open,
                                     said_.commitment);
    }

    [[nodiscard]] std::optional<Bytes> hear_nonce(View message) {
        const auto body = ExchangeMessage::read(message, ExchangeStep::PhoneNonce, 32);
        const auto secret = body ? crypto_.agree(keys_.secret, said_.phone_open) : std::nullopt;
        if (!secret) {
            finish(ExchangeEnd::Meddled);
            return std::nullopt;
        }
        said_.phone_nonce = bytes_at(*body, 0);
        agreement_.emplace(crypto_, said_, *secret);
        // From here on the other side knows the number, so this was one of the guesses.
        limit_.use();
        state_ = State::ShowingNumber;
        next_ = ExchangeStep::PhoneProof;
        return ExchangeMessage::make(ExchangeStep::GlassesNonce, said_.glasses_nonce);
    }

    void hear_proof(View message) {
        const auto body = ExchangeMessage::read(message, ExchangeStep::PhoneProof, 32);
        has_proof_ = body && agreement_->is_phone_proof(bytes_at(*body, 0));
        // Nothing else may come after it.
        next_ = ExchangeStep::GlassesProof;
        if (!has_proof_) {
            finish(ExchangeEnd::Meddled);
        }
    }

    void finish(ExchangeEnd end) {
        if (state_ != State::Over) {
            state_ = State::Over;
            end_ = end;
        }
    }

    const ICrypto<Crypto>& crypto_;
    ExchangeLimit& limit_;
    double ends_at_;
    KeyPair keys_;
    Transcript said_;
    std::optional<Agreement<Crypto>> agreement_;
    State state_ = State::Waiting;
    ExchangeStep next_ = ExchangeStep::PhoneBegins;
    ExchangeEnd end_ = ExchangeEnd::None;
    bool has_proof_ = false;
};

}  // namespace vw::pairing
