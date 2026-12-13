#pragma once

#include <VWClientCore/Ownership/CityQuestion.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/CityPlan.hpp>
#include <VWShared/Land/OwnArea.hpp>
#include <VWShared/Land/OwnGroup.hpp>
#include <VWShared/Packets/Friends/VWFriendRequestPacket.hpp>
#include <VWShared/Packets/Groups/VWGroupRequestPacket.hpp>
#include <VWShared/Packets/Groups/VWOwnGroupsPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryReadPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryRequestPacket.hpp>
#include <VWShared/Packets/Land/VWCityPacket.hpp>
#include <VWShared/Packets/Land/VWCityUsesPacket.hpp>
#include <VWShared/Packets/Land/VWCityUsesQuestionPacket.hpp>
#include <VWShared/Packets/Land/VWEntryRefusedPacket.hpp>
#include <VWShared/Packets/Land/VWLandAccessPacket.hpp>
#include <VWShared/Packets/Land/VWLandAccessQuestionPacket.hpp>
#include <VWShared/Packets/Land/VWLandAnswerPacket.hpp>
#include <VWShared/Packets/Land/VWLandFactsPacket.hpp>
#include <VWShared/Packets/Land/VWLandQuestionPacket.hpp>
#include <VWShared/Packets/Land/VWLandRequestPacket.hpp>
#include <VWShared/Packets/Land/VWLandRightsPacket.hpp>
#include <VWShared/Packets/Land/VWOwnLandPacket.hpp>
#include <VWShared/Packets/Looks/VWLookRequestPacket.hpp>
#include <VWShared/Packets/Objects/VWThingRequestPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerJoinedPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerLeftPacket.hpp>
#include <VWShared/Packets/Session/VWWelcomePacket.hpp>

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace vw::client {

/// What the server has told this player about who owns land.
class KnownLand {
public:
    using Areas = std::shared_ptr<const std::vector<land::OwnArea>>;
    using Cities = std::map<land::CityPlace, std::shared_ptr<const land::CityPlan>>;

    void operator()(const packets::VWOwnLandPacket& packet);
    void operator()(const packets::VWCityPacket& packet);
    void operator()(const packets::VWOwnGroupsPacket& packet);
    void operator()(const packets::VWLandRightsPacket& packet) { rights_ = packet; }
    void operator()(const packets::VWEntryRefusedPacket& packet) { closed_land_ = packet.area(); }
    void operator()(const packets::VWLandAnswerPacket& packet) { answers_.push_back(packet); }
    void operator()(const packets::VWLandFactsPacket& packet) { facts_ = packet; }
    void operator()(const packets::VWLandAccessPacket& packet) { access_ = packet; }
    void operator()(const packets::VWCityUsesPacket& packet) { city_uses_ = packet.uses(); }

    void operator()(const packets::VWWelcomePacket& packet) {
        people_[packet.player()] = packet.person();
    }
    void operator()(const packets::VWPlayerJoinedPacket& packet) {
        people_[packet.player()] = packet.person();
    }
    void operator()(const packets::VWPlayerLeftPacket& packet) { people_.erase(packet.player()); }

    /// Whom to name in a request. Empty for guests and for those out of sight.
    [[nodiscard]] std::optional<PersonId> person_of(PlayerId player) const;

    /// The other way round. Empty for those out of sight.
    [[nodiscard]] std::optional<PlayerId> player_of(PersonId person) const;

    /// The player and everyone in sight. Guests have an empty id.
    [[nodiscard]] const std::map<PlayerId, PersonId>& people() const { return people_; }

    /// All land of the player and their groups, in the whole world. Never null. A change
    /// brings a new list, so one that was taken stays as it is.
    [[nodiscard]] const Areas& own_land() const { return own_land_; }
    /// Grows with every change to own_land().
    [[nodiscard]] std::uint64_t own_land_change_count() const { return own_land_changes_; }

    /// Null for a city that the server has not told about, which it does for those near the
    /// player. All other ground there is free.
    [[nodiscard]] std::shared_ptr<const land::CityPlan> city_at(const land::CityPlace& place) const;
    [[nodiscard]] const Cities& cities() const { return cities_; }
    /// Grows with every change to what city_at() returns.
    [[nodiscard]] std::uint64_t city_change_count() const { return city_changes_; }

    [[nodiscard]] const std::vector<land::OwnGroup>& groups() const { return groups_; }

    /// What the player may do where they stand. Empty until the server says it.
    [[nodiscard]] const std::optional<packets::VWLandRightsPacket>& rights() const {
        return rights_;
    }

    /// The land that did not let the player in, once for each time it is mentioned.
    [[nodiscard]] std::optional<AreaId> take_closed_land() {
        return std::exchange(closed_land_, std::nullopt);
    }

    /// A packet that asks for something, with a number that the answer will have.
    [[nodiscard]] packets::VWLandRequestPacket request_for(land::LandRequest deed) {
        return {++request_count_, std::move(deed)};
    }
    [[nodiscard]] packets::VWGroupRequestPacket request_for(land::GroupRequest deed) {
        return {++request_count_, std::move(deed)};
    }
    [[nodiscard]] packets::VWFriendRequestPacket request_for(land::FriendRequest deed) {
        return {++request_count_, std::move(deed)};
    }
    [[nodiscard]] packets::VWLookRequestPacket request_for(avatar::WearLook deed) {
        return {++request_count_, std::move(deed)};
    }
    [[nodiscard]] packets::VWInventoryRequestPacket request_for(inventory::InventoryRequest deed) {
        return {++request_count_, std::move(deed)};
    }
    /// The same for what is in an item.
    [[nodiscard]] packets::VWInventoryReadPacket request_for(inventory::EntryId item) {
        return {++request_count_, item};
    }
    [[nodiscard]] packets::VWThingRequestPacket request_for(const things::ThingRequest& deed) {
        return {++request_count_, deed};
    }
    /// The same for a question about the land at a place, which must be valid.
    [[nodiscard]] packets::VWLandQuestionPacket request_for(const wire::WorldPosition& place) {
        return {++request_count_, place};
    }
    /// The same for a question about who may do what on a piece of land.
    [[nodiscard]] packets::VWLandAccessQuestionPacket request_for(AreaId area) {
        return {++request_count_, area};
    }
    /// The same for a question about the cities so many metres around a place.
    [[nodiscard]] packets::VWCityUsesQuestionPacket request_for(const CityQuestion& question) {
        return {++request_count_, question.around, question.metres};
    }
    /// What the server last said about a place that the player asked about, once. Who owns
    /// it and where its borders are is in city_at().
    [[nodiscard]] std::optional<packets::VWLandFactsPacket> take_facts() {
        return std::exchange(facts_, std::nullopt);
    }
    /// The same about who may do what on a piece of land.
    [[nodiscard]] std::optional<packets::VWLandAccessPacket> take_access() {
        return std::exchange(access_, std::nullopt);
    }
    /// The last answer about which cities there are, once. Null when none came.
    [[nodiscard]] std::shared_ptr<const land::CityUses> take_city_uses() {
        return std::exchange(city_uses_, nullptr);
    }
    /// The answers that came since the last call.
    [[nodiscard]] std::vector<packets::VWLandAnswerPacket> take_answers() {
        return std::exchange(answers_, {});
    }
    /// Only those to these `requests`. The others wait for whoever asked for them.
    [[nodiscard]] std::vector<packets::VWLandAnswerPacket> take_answers_to(const auto& requests) {
        std::vector<packets::VWLandAnswerPacket> taken;
        std::erase_if(answers_, [&](const packets::VWLandAnswerPacket& answer) {
            const auto is_wanted = requests.contains(answer.request());
            if (is_wanted) {
                taken.push_back(answer);
            }
            return is_wanted;
        });
        return taken;
    }

private:
    std::map<PlayerId, PersonId> people_;
    Areas own_land_ = std::make_shared<const std::vector<land::OwnArea>>();
    /// The parts so far of a list that is still arriving.
    std::vector<land::OwnArea> arriving_;
    std::uint64_t own_land_changes_ = 0;
    Cities cities_;
    std::uint64_t city_changes_ = 0;
    std::vector<land::OwnGroup> groups_;
    std::optional<packets::VWLandRightsPacket> rights_;
    std::optional<AreaId> closed_land_;
    std::vector<packets::VWLandAnswerPacket> answers_;
    std::optional<packets::VWLandFactsPacket> facts_;
    std::optional<packets::VWLandAccessPacket> access_;
    std::shared_ptr<const land::CityUses> city_uses_;
    std::uint32_t request_count_ = 0;
};

}  // namespace vw::client
