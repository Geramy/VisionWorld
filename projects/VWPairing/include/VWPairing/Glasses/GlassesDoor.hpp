#pragma once

#include <VWPairing/Glasses/PairingDesk.hpp>
#include <VWPairing/Link/Handshake.hpp>
#include <VWPairing/Link/Knock.hpp>
#include <VWPairing/Link/PairedConnection.hpp>
#include <VWPairing/Typing/GlassesWords.hpp>
#include <VWShared/Net/TcpListener.hpp>

#include <algorithm>
#include <map>
#include <span>
#include <utility>
#include <vector>

namespace vw::pairing {

/// The port of the glasses. It lets paired phones in, and while the pairing page is open one
/// that wants to pair. Make it only while one of both is possible, so that there is no port
/// without need.
template <typename Crypto>
class GlassesDoor {
public:
    static constexpr std::size_t kMostWaiting = 4;
    /// Time to say who it is, and then to show that it is there now.
    static constexpr double kSecondsToKnock = 5.0;

    /// `crypto` must outlive this. Throws std::system_error when the address cannot be used.
    GlassesDoor(const ICrypto<Crypto>& crypto, const net::SocketAddress& address)
        : crypto_(crypto), listener_(address), desk_(crypto) {}

    [[nodiscard]] std::uint16_t port() const { return listener_.port(); }
    [[nodiscard]] PairingDesk<Crypto>& desk() { return desk_; }
    [[nodiscard]] const PairingDesk<Crypto>& desk() const { return desk_; }

    /// Connections of a pair that is gone end at once. The phone is told, but not waited for.
    void set_pairs(std::vector<PairKeys> pairs) {
        pairs_ = std::move(pairs);
        std::erase_if(unproven_, [&](const auto& entry) { return !is_pair(entry.pair); });
        std::erase_if(phones_, [&](auto& entry) {
            if (is_pair(entry.first)) {
                return false;
            }
            entry.second.say(LinkWord::Removed);
            return true;
        });
    }

    void advance(double now) {
        take_in(now);
        hear_knocks(now);
        prove(now);
        desk_.advance(now);
        for (auto& [pair, phone] : phones_) {
            phone.advance();
            hear(pair, phone);
            if (phone.is_removed()) {
                removed_.push_back(pair);
            }
        }
        std::erase_if(phones_, [](const auto& entry) { return !entry.second.is_open(); });
    }

    [[nodiscard]] bool is_connected(const Bytes32& pair) const { return phones_.contains(pair); }
    [[nodiscard]] std::size_t connected() const { return phones_.size(); }
    /// The pairs that their phone has deleted since the last call.
    [[nodiscard]] std::vector<Bytes32> take_removed() { return std::exchange(removed_, {}); }

    struct News {
        Bytes32 phone;
        /// Nothing when it has just connected.
        std::optional<PhoneWord> word;
    };
    /// What the phones have done since the last call, in that order.
    [[nodiscard]] std::vector<News> take_news() { return std::exchange(news_, {}); }
    /// A phone that is gone hears nothing.
    void tell(const Bytes32& phone, const GlassesWord& word) {
        if (const auto found = phones_.find(phone); found != phones_.end()) {
            found->second.say(to_bytes(word));
        }
    }

private:
    struct Guest {
        net::TcpConnection connection;
        double until;
    };
    /// Knows the key, but its first message may be an old one that somebody repeats.
    struct Unproven {
        Bytes32 pair;
        PairedConnection<Crypto> connection;
        double until;
    };

    void take_in(double now) {
        while (guests_.size() + unproven_.size() < kMostWaiting) {
            auto next = listener_.accept_socket();
            if (!next) {
                return;
            }
            guests_.push_back({net::TcpConnection{std::move(next->first)}, now + kSecondsToKnock});
            guests_.back().connection.allow_frames_of(Knock::kLongest);
        }
    }

    void hear_knocks(double now) {
        std::erase_if(guests_, [&](Guest& guest) {
            const auto heard = Frames::hear(guest.connection);
            if (heard.messages.empty()) {
                return !heard.is_open || now >= guest.until;
            }
            // An honest phone waits for the answer before it says more.
            if (heard.messages.size() == 1 && heard.is_open) {
                open_for(std::move(guest.connection), heard.messages[0], now);
            }
            return true;
        });
    }

    void open_for(net::TcpConnection guest, View message, double now) {
        const auto knock = Knock::read(message);
        if (!knock) {
            return;
        }
        if (knock->first == Knock::Purpose::Pair) {
            desk_.begin(std::move(guest), knock->second, now);
            return;
        }
        for (const auto& pair : pairs_) {
            auto answer = Handshake<Crypto>{crypto_, pair.session}.answer(knock->second);
            if (!answer) {
                continue;
            }
            if (Frames::send(guest, answer->message)) {
                unproven_.push_back({pair.name, {std::move(guest), std::move(answer->link)},
                                     now + kSecondsToKnock});
            }
            return;
        }
    }

    void prove(double now) {
        std::erase_if(unproven_, [&](Unproven& entry) {
            entry.connection.advance();
            if (!entry.connection.has_heard()) {
                return !entry.connection.is_open() || now >= entry.until;
            }
            phones_.insert_or_assign(entry.pair, std::move(entry.connection));
            news_.push_back({entry.pair, std::nullopt});
            return true;
        });
    }

    void hear(const Bytes32& name, PairedConnection<Crypto>& phone) {
        for (const auto& message : phone.take_heard()) {
            auto word = read_phone_word(message);
            if (!word) {
                phone.end();
                return;
            }
            news_.push_back({name, std::move(word)});
        }
    }

    [[nodiscard]] bool is_pair(const Bytes32& name) const {
        return std::ranges::any_of(pairs_, [&](const auto& pair) { return pair.name == name; });
    }

    const ICrypto<Crypto>& crypto_;
    net::TcpListener listener_;
    PairingDesk<Crypto> desk_;
    std::vector<PairKeys> pairs_;
    std::vector<Guest> guests_;
    std::vector<Unproven> unproven_;
    std::map<Bytes32, PairedConnection<Crypto>> phones_;
    std::vector<Bytes32> removed_;
    std::vector<News> news_;
};

}  // namespace vw::pairing
