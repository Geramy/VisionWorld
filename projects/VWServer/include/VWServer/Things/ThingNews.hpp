#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWServer/Things/BuildingRules.hpp>
#include <VWServer/Things/ThingView.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Objects/VWThingsPacket.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace vw::server {

/// Tells players about the things around them, the nearest first: each square whole once,
/// and afterwards what changed there.
class ThingNews {
public:
    /// `turns_per_second` is how often each player is told something.
    ThingNews(const BuildingRules& rules, float turns_per_second)
        : sight_metres_(rules.sight_metres),
          bytes_per_turn_(static_cast<std::int64_t>(static_cast<float>(rules.bytes_per_second) /
                                                    turns_per_second)) {}

    /// Something was stored, and `books` have it already.
    void note(const land::LandChanges& changes, const land::LandBooks& books);
    /// Another server changed things, and nobody knows which.
    void start_over();

    /// The turn of `viewer`, who stands at `place`.
    template <typename Transport>
    void tell(net::ITransport<Transport>& transport, PeerId peer, PersonId viewer, ThingView& view,
              const wire::WorldPosition& place, const land::LandBooks& books) {
        if (const auto changed = new_eyes_.find(viewer);
            changed != new_eyes_.end() && view.eyes != changed->second) {
            view.eyes = changed->second;
            view.look_again();
        }
        view.bytes_left = std::min(view.bytes_left + bytes_per_turn_, bytes_per_turn_);
        if (knows_all(view, place)) {
            return;
        }
        for (const auto& square : left_behind(view, place, books.land)) {
            transport.send(peer, packets::VWThingsPacket{{.square = square, .starts_over = true}});
        }
        for (const auto& square : squares_around(place, sight_metres_, books.land)) {
            auto& told = view.squares[square];
            const auto newest = edition_of(square);
            if (told.edition == newest) {
                continue;
            }
            if (view.bytes_left <= 0 || transport.unsent_bytes(peer) >= kMaxWaitingBytes) {
                return;
            }
            for (auto& part : news_of(square, told, viewer, books)) {
                name_owners(part, books);
                view.bytes_left -= size_of(part);
                transport.send(peer, packets::VWThingsPacket{std::move(part)});
            }
            told.edition = newest;
        }
        view.complete_at = place;
        view.complete_edition = edition_;
    }

    /// The squares of claimed cities that `place` sees, the nearest first.
    [[nodiscard]] static std::vector<things::ThingSquare> squares_around(
        const wire::WorldPosition& place, float sight_metres, const land::LandMap& land);

private:
    using News = packets::VWThingsPacket::News;

    /// Nothing is added while this much waits for a player.
    static constexpr std::size_t kMaxWaitingBytes = std::size_t{64} * 1024;
    /// Nobody looks around again before they went this far.
    static constexpr float kStepMetres = 16.0F;
    /// Squares this much further away than one can see are forgotten.
    static constexpr float kMarginMetres = 64.0F;
    /// Whoever missed more than this gets the whole square.
    static constexpr std::size_t kMostRemembered = 256;

    struct Change {
        std::uint64_t edition = 0;
        ThingId thing{};
    };

    [[nodiscard]] bool knows_all(const ThingView& view, const wire::WorldPosition& place) const;
    /// Forgets squares that are too far away or in no city any more, and returns those that
    /// had things.
    [[nodiscard]] std::vector<things::ThingSquare> left_behind(ThingView& view,
                                                               const wire::WorldPosition& place,
                                                               const land::LandMap& land) const;
    [[nodiscard]] std::uint64_t edition_of(const things::ThingSquare& square) const;
    /// What someone who was told that much has to hear.
    [[nodiscard]] std::vector<News> news_of(const things::ThingSquare& square,
                                            ThingView::Told& told, PersonId viewer,
                                            const land::LandBooks& books) const;
    /// Without those of people whose things are hidden.
    [[nodiscard]] static std::vector<things::Thing> things_in(const things::ThingSquare& square,
                                                              PersonId viewer,
                                                              const land::LandBooks& books);
    static void name_owners(News& news, const land::LandBooks& books);
    [[nodiscard]] static std::int64_t size_of(const News& news);

    float sight_metres_;
    std::int64_t bytes_per_turn_;
    /// Counts up with every change. What nobody changed has the edition of the start.
    std::uint64_t edition_ = 1;
    std::uint64_t start_ = 1;
    /// When people last blocked somebody or stopped it, as they see things differently then.
    std::map<PersonId, std::uint64_t> new_eyes_;
    /// The last changes of each square, the oldest first.
    std::map<things::ThingSquare, std::vector<Change>> changes_;
};

}  // namespace vw::server
