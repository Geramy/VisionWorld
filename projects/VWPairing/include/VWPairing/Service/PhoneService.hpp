#pragma once

#include <VWPairing/Finding/Announcement.hpp>
#include <VWPairing/Finding/Finder.hpp>
#include <VWPairing/Mode/Sighting.hpp>
#include <VWPairing/Phone/PairingCall.hpp>
#include <VWPairing/Phone/PhoneLink.hpp>
#include <VWPairing/Service/PairList.hpp>

#include <chrono>
#include <memory>
#include <optional>

namespace vw::pairing {

/// Why the person cannot pair now.
enum class PhoneRefusal { None, NoGlasses, SeveralGlasses, NoAnswer, TooManyTries };

/// Pairing on the phone as it goes on from moment to moment: it looks for glasses, connects to
/// its own, and pairs when the person asks for it. Calls may wait for the network, so it needs
/// a thread of its own. Times are in seconds.
template <typename Crypto, typename Store>
class PhoneService {
public:
    /// How things stand, for the page and for ModeChooser.
    struct News {
        /// False when the person does not let the app look at their network.
        bool may_look = true;
        Glasses sighting = Glasses::None;
        PhoneRefusal refusal = PhoneRefusal::None;
        bool is_pairing = false;
        bool asks_for_number = false;
        bool waits_for_yes = false;
        /// How often the person typed a number that is not that of the glasses.
        int wrong_numbers = 0;
        /// How the last try ended.
        ExchangeEnd end = ExchangeEnd::None;
        std::vector<Pair> pairs;
        /// The name of the pair that is connected.
        std::optional<Bytes32> connected;
        /// The glasses of the person are there, but did not let this phone in.
        bool is_refused = false;
    };

    /// `crypto` must outlive this.
    PhoneService(const ICrypto<Crypto>& crypto, Store store, DeviceKind kind)
        : crypto_(crypto), kind_(kind), pairs_(std::move(store)) {}


    void open_page() {
        limit_.page_opened();
        refusal_ = PhoneRefusal::None;
        end_ = ExchangeEnd::None;
    }
    void close_page() { call_.reset(); }

    /// Only when the person touches the button; see PairingCall.
    PhoneRefusal begin(double now) {
        end_ = ExchangeEnd::None;
        refusal_ = try_to_begin(now);
        return refusal_;
    }
    typename PhonePairing<Crypto>::Typed type(std::uint32_t number, double now) {
        return call_ ? call_->type(number, now) : PhonePairing<Crypto>::Typed::Over;
    }

    /// Tells the glasses if they are there, and does not wait for them.
    void remove(const Bytes32& name) {
        if (link_ && link_->pair == name) {
            link_->connection.say(LinkWord::Removed);
            link_.reset();
        }
        forget(name);
    }

    /// Call it many times a second. `date` is seconds since 1970.
    void advance(double now, std::uint64_t date) {
        look(now);
        if (call_) {
            call_->advance(now);
            if (const auto keys = call_->pairing().pair()) {
                is_kept_ = pairs_.add({.keys = *keys, .other = DeviceKind::Glasses, .paired_at = date});
            }
            if (call_->pairing().state() == PhonePairing<Crypto>::State::Over) {
                const bool is_lost = call_->pairing().end() == ExchangeEnd::Paired && !is_kept_;
                end_ = is_lost ? ExchangeEnd::NotKept : call_->pairing().end();
                call_.reset();
            }
        }
        keep_link(now);
    }

    [[nodiscard]] bool is_resting() const { return !call_ && !link_; }
    /// Null while nobody pairs.
    [[nodiscard]] const PhonePairing<Crypto>* pairing() const { return call_ ? &call_->pairing() : nullptr; }
    /// True once after each pairing that worked.
    [[nodiscard]] bool take_paired() { return std::exchange(is_kept_, false); }
    [[nodiscard]] const std::vector<Pair>& pairs() const { return pairs_.all(); }
    [[nodiscard]] bool is_connected() const { return link_.has_value(); }
    [[nodiscard]] News news() const {
        using State = typename PhonePairing<Crypto>::State;
        const auto* current = pairing();
        return {.may_look = !finder_.is_refused(),
                .sighting = sighting(),
                .refusal = refusal_,
                .is_pairing = current != nullptr,
                .asks_for_number = current != nullptr && current->state() == State::AskingForNumber,
                .waits_for_yes = current != nullptr && current->state() == State::WaitingForYes,
                .wrong_numbers = current != nullptr ? current->wrong_numbers() : 0,
                .end = end_,
                .pairs = pairs_.all(),
                .connected = link_ ? std::optional{link_->pair} : std::nullopt,
                .is_refused = is_refused_};
    }

    [[nodiscard]] Glasses sighting() const {
        if (link_) {
            return Glasses::Own;
        }
        const auto found = finder_.glasses();
        const bool is_any_open = std::ranges::any_of(
            found, [](const auto& each) { return Announcement::is_page_open(each.said); });
        return is_any_open ? Glasses::Unpaired : Glasses::None;
    }

private:
    static constexpr std::chrono::milliseconds kPatience{1'500};
    static constexpr double kSecondsBetween = 5.0;
    static constexpr double kSecondsToNext = 1.0;

    struct Link {
        struct Way {
            PairKeys pair;
            net::SocketAddress glasses;
        };

        Bytes32 pair;
        PairedConnection<Crypto> connection;
    };

    [[nodiscard]] PhoneRefusal try_to_begin(double now) {
        std::optional<net::SocketAddress> glasses;
        for (const auto& found : finder_.glasses()) {
            if (Announcement::is_page_open(found.said)) {
                if (glasses && !glasses->is_same_host(found.address)) {
                    return PhoneRefusal::SeveralGlasses;
                }
                glasses = found.address;
            }
        }
        return glasses ? begin_with(*glasses, now) : PhoneRefusal::NoGlasses;
    }
    [[nodiscard]] PhoneRefusal begin_with(const net::SocketAddress& glasses, double now) {
        if (!limit_.allows_one()) {
            return PhoneRefusal::TooManyTries;
        }
        call_ = PairingCall<Crypto>::begin({crypto_, limit_, kind_}, glasses, kPatience, now);
        return call_ ? PhoneRefusal::None : PhoneRefusal::NoAnswer;
    }

    /// How it once began is no news any more.
    void forget(const Bytes32& name) {
        pairs_.remove(name);
        end_ = ExchangeEnd::None;
    }

    /// Looks again from time to time after the system refused, as the person may have changed
    /// the settings.
    void look(double now) {
        finder_.advance();
        if (!finder_.is_looking() && now >= look_at_) {
            look_at_ = now + kSecondsBetween;
            finder_.start();
        }
    }

    void keep_link(double now) {
        if (link_) {
            link_->connection.advance();
            if (link_->connection.is_removed()) {
                forget(link_->pair);
            }
            if (!link_->connection.is_open()) {
                link_.reset();
            }
            return;
        }
        if (now < connect_at_) {
            return;
        }
        connect_at_ = now + kSecondsBetween;
        std::vector<typename Link::Way> ways;
        for (const auto& found : finder_.glasses()) {
            for (const auto& pair : pairs_.all()) {
                if (Announcement::is_from(crypto_, found.said, pair.keys.hint)) {
                    ways.push_back({pair.keys, found.address});
                }
            }
        }
        if (!ways.empty()) {
            // Anybody can repeat what the glasses said, so each of them gets its turn.
            connect_at_ = now + (ways.size() > 1 ? kSecondsToNext : kSecondsBetween);
            const auto& way = ways[next_way_++ % ways.size()];
            connect(way.pair, way.glasses);
        }
    }

    void connect(const PairKeys& pair, const net::SocketAddress& glasses) {
        auto connection = PhoneLink<Crypto>::open(crypto_, pair, glasses, kPatience);
        is_refused_ = !connection;
        if (connection) {
            link_.emplace(Link{pair.name, std::move(*connection)});
        }
    }

    const ICrypto<Crypto>& crypto_;
    DeviceKind kind_;
    PairList<Store> pairs_;
    Finder finder_;
    ExchangeLimit limit_;
    std::unique_ptr<PairingCall<Crypto>> call_;
    std::optional<Link> link_;
    double connect_at_ = 0.0;
    std::size_t next_way_ = 0;
    double look_at_ = 0.0;
    bool is_kept_ = false;
    bool is_refused_ = false;
    PhoneRefusal refusal_ = PhoneRefusal::None;
    ExchangeEnd end_ = ExchangeEnd::None;
};

}  // namespace vw::pairing
