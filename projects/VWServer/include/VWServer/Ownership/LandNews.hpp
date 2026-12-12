#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWServer/Ownership/BorderGuard.hpp>
#include <VWServer/Ownership/CityPlans.hpp>
#include <VWServer/Ownership/LandVisitor.hpp>
#include <VWServer/Ownership/OwnLand.hpp>
#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Groups/VWOwnGroupsPacket.hpp>
#include <VWShared/Packets/Land/VWCityPacket.hpp>
#include <VWShared/Packets/Land/VWLandRightsPacket.hpp>
#include <VWShared/Packets/Land/VWOwnLandPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw::server {

/// Tells players about land: their own, that around them, and what they may do where
/// they stand. It compares how things are with what each was told.
class LandNews {
public:
    explicit LandNews(const land::LandBooks& books) : plans_(books) {}

    /// Something was stored. Empty when nobody knows what changed.
    void note(const std::optional<land::LandChanges>& changes, const land::LandBooks& books) {
        ++change_count_;
        if (changes) {
            plans_.note(*changes, books);
        } else {
            plans_.start_over(books);
        }
    }

    template <typename Transport>
    void tell(net::ITransport<Transport>& transport, const PlayerSession& session,
              LandVisitor& visitor, const land::LandBooks& books, const BorderGuard& guard,
              TimePoint now) {
        const auto peer = session.peer();
        const auto& place = session.avatar().position();
        const auto has_room = [&] { return transport.unsent_bytes(peer) < kMaxWaitingBytes; };
        if (has_room() && visitor.own_land_at != change_count_) {
            visitor.own_land_at = change_count_;
            tell_own(transport, peer, visitor, books);
        }
        while (has_room()) {
            const auto* plan = plans_.next_for(visitor.cities, land::CityPlace::containing(place),
                                               books, now);
            if (plan == nullptr) {
                break;
            }
            transport.send(peer, *plan);
        }
        const auto* area = books.land.area_at(place);
        const auto rights =
            area == nullptr
                ? packets::VWLandRightsPacket{std::nullopt, {land::Action::Enter}}
                : packets::VWLandRightsPacket{area->id, guard.rights_on(*area)};
        if (visitor.rights != rights) {
            visitor.rights = rights;
            transport.send(peer, rights);
        }
    }

private:
    /// Nothing is added while this much waits for a player, as in `PresenceNews`.
    static constexpr std::size_t kMaxWaitingBytes = std::size_t{64} * 1024;

    template <typename Transport>
    static void tell_own(net::ITransport<Transport>& transport, PeerId peer, LandVisitor& visitor,
                         const land::LandBooks& books) {
        auto groups = OwnLand::groups_of(visitor.person, books);
        if (visitor.own_groups != groups) {
            transport.send(peer, packets::VWOwnGroupsPacket{groups});
            visitor.own_groups = std::move(groups);
        }
        auto areas = OwnLand::areas_of(visitor.person, books);
        if (visitor.own_land != areas) {
            for (const auto& part : packets::VWOwnLandPacket::parts_of(areas)) {
                transport.send(peer, part);
            }
            visitor.own_land = std::move(areas);
        }
    }

    CityPlans plans_;
    std::uint64_t change_count_ = 0;
};

}  // namespace vw::server
