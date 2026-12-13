#pragma once

#include "../World/Cities.hpp"

#include <VWServer/Ownership/OwnershipDesk.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>

#include <gtest/gtest.h>

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace vw::server {

/// What one headset heard about land, people and things.
struct Heard {
    std::map<std::uint32_t, packets::VWLandAnswerPacket> answers;
    std::map<land::CityPlace, std::shared_ptr<const land::CityPlan>> cities;
    std::size_t city_packets = 0;
    std::vector<land::OwnArea> own_land;
    std::vector<land::OwnGroup> own_groups;
    std::optional<packets::VWLandRightsPacket> rights;
    std::vector<AreaId> refusals;
    land::OwnFriends friends;
    std::map<PersonId, land::FriendPresence> presences;
    std::size_t friend_packets = 0;
    std::vector<chat::Message> messages;
    std::vector<packets::VWChatAnswerPacket> chat_answers;
    std::vector<packets::VWChatLostPacket> lost;
    /// Of the player they heard about last.
    std::shared_ptr<const avatar::AvatarLook> own_look;
    std::vector<inventory::InventoryPage> inventory_pages;
    std::map<std::uint32_t, ByteBuffer> contents;
    std::vector<inventory::ShownGift> gifts;
    std::vector<PlayerId> neighbours;
    std::size_t neighbour_packets = 0;
    std::vector<packets::VWPassOnPacket> passed_on;
    std::map<things::ThingSquare, std::map<ThingId, things::Thing>> things;
    std::size_t thing_count = 0;
    std::map<PersonId, std::string> thing_owners;

    void operator()(const packets::VWLandAnswerPacket& answer) {
        answers.insert_or_assign(answer.request(), answer);
    }
    void operator()(const packets::VWCityPacket& city) {
        ++city_packets;
        cities[city.plan()->place] = city.plan();
    }
    void operator()(const packets::VWOwnLandPacket& land) {
        if (land.is_first()) {
            own_land.clear();
        }
        own_land.insert(own_land.end(), land.areas().begin(), land.areas().end());
    }
    void operator()(const packets::VWOwnGroupsPacket& groups) { own_groups = groups.groups(); }
    void operator()(const packets::VWLandRightsPacket& all) { rights = all; }
    void operator()(const packets::VWEntryRefusedPacket& refused) {
        refusals.push_back(refused.area());
    }
    void operator()(const packets::VWFriendsPacket& all) {
        ++friend_packets;
        friends = all.all();
    }
    void operator()(const packets::VWFriendPresencePacket& packet) {
        ++friend_packets;
        presences[packet.person()] = packet.presence();
    }
    void operator()(const packets::VWChatMessagePacket& packet) {
        messages.push_back(packet.message());
    }
    void operator()(const packets::VWChatAnswerPacket& answer) { chat_answers.push_back(answer); }
    void operator()(const packets::VWChatLostPacket& packet) { lost.push_back(packet); }
    void operator()(const packets::VWPlayerLookPacket& packet) { own_look = packet.look(); }
    void operator()(const packets::VWInventoryPagePacket& packet) {
        inventory_pages.push_back(packet.page());
    }
    void operator()(const packets::VWGiftsPacket& packet) { gifts = packet.gifts(); }
    void operator()(const packets::VWInventoryContentPacket& packet) {
        contents[packet.request()] = packet.bytes();
    }
    void operator()(const packets::VWNeighboursPacket& packet) {
        ++neighbour_packets;
        neighbours = packet.players();
    }
    void operator()(const packets::VWPassOnPacket& packet) { passed_on.push_back(packet); }
    void operator()(const packets::VWThingsPacket& packet) {
        const auto& news = packet.news();
        auto& there = things[news.square];
        if (news.starts_over) {
            there.clear();
        }
        for (const auto& thing : news.things) {
            there.insert_or_assign(thing.id, thing);
        }
        for (const auto id : news.gone) {
            there.erase(id);
        }
        if (there.empty()) {
            things.erase(news.square);
        }
        thing_count += news.things.size();
        thing_owners.insert(news.owners.begin(), news.owners.end());
    }
    void operator()(const auto&) {}
};

/// Hands every packet straight to the headset it is for.
class HearingTransport : public net::ITransport<HearingTransport> {
public:
    std::map<PeerId, Heard> heard;
    /// Those far away without a tunnel.
    std::set<PeerId> overheard;
    /// Whom the network was told to join last.
    std::map<PeerId, std::vector<net::Acquaintance>> introduced;
    /// Whether it knew them all.
    bool knows_all = true;

private:
    friend class net::ITransport<HearingTransport>;

    bool do_send(PeerId to, packets::Channel channel, const ByteBuffer& frame) {
        auto& ear = heard[to];
        EXPECT_EQ(packets::ClientDispatcher::dispatch(channel, frame,
                                                      [&](const auto& packet) { ear(packet); }),
                  packets::DispatchResult::Handled);
        return true;
    }
    static std::size_t do_unsent_bytes(PeerId) { return 0; }
    bool do_keeps_private(PeerId peer) { return !overheard.contains(peer); }
    bool do_introduce(PeerId to, std::span<const net::Acquaintance> others) {
        introduced[to] = {others.begin(), others.end()};
        return knows_all;
    }
};

/// Players and the desk they ask for land, without the rest of a world. The spawn is in
/// the city 0, 0.
class LandTown : public testing::Test {
protected:
    using Desk = OwnershipDesk<land::MemoryLandStore>;

    static constexpr PeerId kAnn{1};
    static constexpr PeerId kBob{2};
    static constexpr PeerId kCat{3};

    void SetUp() override { open(); }

    void open() {
        desk_ = std::make_unique<Desk>(store_, rules_, kSpawn);
        sessions_ = SessionTable{};
        transport_.heard.clear();
    }

    /// Each peer wears a headset of their own and shows who they are.
    land::Outcome<PersonId> enter(PeerId peer) {
        const auto number = static_cast<std::uint8_t>(peer);
        return enter(peer, PersonKey{{number}}, DeviceKey{number});
    }
    land::Outcome<PersonId> enter(PeerId peer, const std::optional<PersonKey>& key,
                                  const DeviceKey& device) {
        auto person = desk_->arrive(peer, key, device, "Peer");
        if (person) {
            sessions_.join(peer, "Peer", kSpawn, now_).set_person(*person);
            step();
        }
        return person;
    }

    /// Everybody gets their turn, after everything so far was stored.
    Desk::Orders step(std::chrono::milliseconds time = std::chrono::milliseconds{100}) {
        EXPECT_TRUE(desk_->finish(std::chrono::seconds{10}));
        now_ += time;
        Desk::Orders all;
        for (int i = 0; i < 8; ++i) {
            auto orders = desk_->step(transport_, sessions_, ground_, now_);
            std::ranges::move(orders.end_visits, std::back_inserter(all.end_visits));
            std::ranges::move(orders.put_out, std::back_inserter(all.put_out));
            std::ranges::move(orders.stored, std::back_inserter(all.stored));
        }
        return all;
    }

    template <typename Deed>
    packets::VWLandAnswerPacket ask(PeerId peer, const Deed& deed) {
        const auto request = ++last_request_;
        if (const auto answer = desk_->ask(peer, Request<Deed>{request, deed}, now_)) {
            return *answer;
        }
        step();
        return transport_.heard[peer].answers.at(request);
    }
    /// The new city, or no id.
    AreaId claim(PeerId peer, const land::CityPlace& place) {
        const auto answer = ask(peer, land::ClaimCity{.place = place, .name = "City"});
        EXPECT_FALSE(answer.refusal());
        return AreaId{answer.made()};
    }

    void stand(PeerId peer, const wire::WorldPosition& place) {
        sessions_.find(peer)->put_at(place, 0, now_);
    }

    [[nodiscard]] const Heard& heard(PeerId peer) { return transport_.heard[peer]; }
    [[nodiscard]] PersonId person(PeerId peer) {
        return *desk_->books().people.person_with(PersonKey{{static_cast<std::uint8_t>(peer)}});
    }

    /// On the ground.
    [[nodiscard]] wire::WorldPosition ground_at(std::int32_t x, std::int32_t z, float local_x,
                                                float local_z) {
        const auto place = kCities.place(x, z, {local_x, 0.0F, local_z});
        return at_height(place, ground_.height_at(place));
    }

    static inline const wire::WorldPosition kSpawn = kCities.place(0, 0, {512, 0, 512});

    OwnershipRules rules_;
    std::shared_ptr<land::MemoryLandStore> store_ = std::make_shared<land::MemoryLandStore>();
    HearingTransport transport_;
    SessionTable sessions_;
    LandStore ground_{nature::LandMaker{}};
    TimePoint now_{std::chrono::hours{1}};
    std::unique_ptr<Desk> desk_;

private:
    template <typename Deed>
    using Request = std::conditional_t<
        std::is_constructible_v<land::LandRequest, const Deed&>, packets::VWLandRequestPacket,
        std::conditional_t<std::is_constructible_v<land::FriendRequest, const Deed&>,
                           packets::VWFriendRequestPacket, packets::VWGroupRequestPacket>>;

    std::uint32_t last_request_ = 0;
};

}  // namespace vw::server
