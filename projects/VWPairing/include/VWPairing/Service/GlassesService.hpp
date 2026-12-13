#pragma once

#include <VWPairing/Finding/Announcement.hpp>
#include <VWPairing/Finding/Announcer.hpp>
#include <VWPairing/Glasses/GlassesDoor.hpp>
#include <VWPairing/Service/PairList.hpp>

#include <functional>
#include <optional>
#include <string>
#include <system_error>

namespace vw::pairing {

/// Pairing on the glasses as it goes on from moment to moment. While no phone is paired and
/// the page is closed, there is neither a port nor an announcement. Times are in seconds.
template <typename Crypto, typename Store>
class GlassesService {
public:
    /// More would not fit into an announcement.
    static constexpr std::size_t kMostPairs = Announcement::kMostPairs;

    /// How things stand, for the page.
    struct News {
        struct Phone {
            Pair pair;
            bool is_connected;
        };
        bool is_page_open = false;
        /// To compare. Empty while nobody is pairing.
        std::optional<std::uint32_t> number;
        ExchangeEnd end = ExchangeEnd::None;
        std::vector<Phone> phones;
    };

    using Listener = std::function<void(const typename GlassesDoor<Crypto>::News&)>;

    /// `crypto` must outlive this. Phones from the time before can come at once.
    GlassesService(const ICrypto<Crypto>& crypto, Store store) : crypto_(crypto), pairs_(std::move(store)) {
        update_door();
    }

    /// Only when the person has shown who they are.
    void open_page(double now) {
        end_ = ExchangeEnd::None;
        is_page_open_ = pairs_.all().size() < kMostPairs;
        update_door();
        if (door_ && is_page_open_) {
            door_->desk().open();
        }
        announce(now);
    }
    void close_page(double now) {
        if (door_) {
            door_->desk().close(now);
            note_end();
        }
        is_page_open_ = false;
        update_door();
        announce(now);
    }

    /// The person says whether their own phone calls the number right.
    void answer(bool is_right, double now) {
        const auto paired = door_ ? door_->desk().answer(is_right, now) : std::nullopt;
        if (!paired) {
            return;
        }
        const bool is_kept = pairs_.add({.keys = paired->keys, .other = paired->kind, .paired_at = date_});
        close_page(now);
        end_ = is_kept ? ExchangeEnd::Paired : ExchangeEnd::NotKept;
    }

    /// Gets what the phones do, on the thread of this service; see GlassesDoor::News.
    void set_listener(Listener listener) { listener_ = std::move(listener); }
    void tell(const Bytes32& phone, const GlassesWord& word) {
        if (door_) {
            door_->tell(phone, word);
        }
    }

    /// Ends the phone's connection at once. How it once began is no news any more.
    void remove(const Bytes32& name, double now) {
        pairs_.remove(name);
        end_ = ExchangeEnd::None;
        update_door();
        announce(now);
    }

    /// Call it many times a second. `date` is seconds since 1970.
    void advance(double now, std::uint64_t date) {
        date_ = date;
        if (!door_) {
            return;
        }
        door_->advance(now);
        for (const auto& news : door_->take_news()) {
            listener_(news);
        }
        for (const auto& name : door_->take_removed()) {
            remove(name, now);
        }
        note_end();
        if (is_page_open_ && door_->desk().is_used_up()) {
            close_page(now);
        }
        announcer_.advance();
        const bool is_due = now >= announce_at_ || (now >= look_at_ && announcer_.is_outdated());
        if (now >= look_at_) {
            look_at_ = now + kSecondsToLook;
        }
        if (is_due) {
            announce(now);
        }
    }

    [[nodiscard]] bool is_resting() const { return !door_; }
    [[nodiscard]] bool is_page_open() const { return door_ && door_->desk().is_open(); }
    [[nodiscard]] std::optional<std::uint32_t> number() const { return door_ ? door_->desk().number() : std::nullopt; }
    /// How the last exchange since the page was opened ended.
    [[nodiscard]] ExchangeEnd end() const { return end_; }
    [[nodiscard]] const std::vector<Pair>& pairs() const { return pairs_.all(); }
    [[nodiscard]] bool is_connected(const Bytes32& name) const { return door_ && door_->is_connected(name); }
    [[nodiscard]] News news() const {
        News news{.is_page_open = is_page_open(), .number = number(), .end = end(), .phones = {}};
        for (const auto& pair : pairs_.all()) {
            news.phones.push_back({pair, is_connected(pair.keys.name)});
        }
        return news;
    }
    /// For a phone that knows the way already.
    [[nodiscard]] std::uint16_t port() const { return door_ ? door_->port() : 0; }

private:
    static constexpr double kSecondsToLook = 5.0;

    /// Opens the port when somebody may come, and closes it when nobody may.
    void update_door() {
        if (pairs_.all().empty() && !is_page_open_) {
            if (door_) {
                // A phone that is still connected hears of it.
                door_->set_pairs({});
            }
            door_.reset();
            return;
        }
        if (!door_) {
            try {
                door_.emplace(crypto_, net::SocketAddress::from_ipv4(0, 0));
            } catch (const std::system_error&) {
                return;
            }
        }
        door_->set_pairs(pairs_.keys());
    }

    void note_end() {
        if (is_page_open_ && door_) {
            end_ = door_->desk().end();
        }
    }

    void announce(double now) {
        announce_at_ = now + Announcement::kSecondsEach;
        const auto said = door_ ? Announcement::make(crypto_, pairs_.hints(), is_page_open_) : std::nullopt;
        if (!said) {
            announcer_.stop();
            return;
        }
        std::string name = "vw-";
        for (const auto byte : View{crypto_.random()}.first(8)) {
            name += {static_cast<char>('a' + (byte & 15)), static_cast<char>('a' + (byte >> 4))};
        }
        if (!announcer_.say(*said, name, door_->port())) {
            announce_at_ = now + kSecondsToLook;
        }
    }

    const ICrypto<Crypto>& crypto_;
    PairList<Store> pairs_;
    std::optional<GlassesDoor<Crypto>> door_;
    Announcer announcer_;
    Listener listener_ = [](const auto&) {};
    bool is_page_open_ = false;
    ExchangeEnd end_ = ExchangeEnd::None;
    double announce_at_ = 0.0;
    double look_at_ = 0.0;
    std::uint64_t date_ = 0;
};

}  // namespace vw::pairing
