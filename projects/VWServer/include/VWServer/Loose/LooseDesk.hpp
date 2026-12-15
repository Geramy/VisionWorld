#pragma once

#include <VWLoose/News/LooseMoveWire.hpp>
#include <VWLoose/News/LooseNews.hpp>
#include <VWLoose/News/LooseWire.hpp>
#include <VWLoose/World/LooseWorld.hpp>
#include <VWServer/Loose/HolderNews.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Objects/VWLooseGripPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseHandsPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseMovesPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseNewsPacket.hpp>

#include <array>
#include <cstdint>
#include <span>
#include <unordered_map>
#include <utility>
#include <vector>

namespace vw::server {

/// Moves the loose things of the world, listens to the hands that hold them, and tells each
/// person about those around them. `Ground` is the part that knows the land.
template <physics::GroundPart Ground>
class LooseDesk {
public:
    /// Somebody who is in the world now.
    struct Guest {
        PeerId peer{};
        PlayerId who{};
        globe::Place feet;
    };

    explicit LooseDesk(Ground ground, unsigned threads = 1) : world_(std::move(ground), threads) {}

    void handle(PlayerId who, const packets::VWLooseGripPacket& packet) {
        const auto& hand = packet.hand();
        auto& guest = guests_[who];
        if (!guest.is_new(hand)) {
            return;
        }
        const auto side = loose::Hand{hand.hand()};
        const physics::BodyId thing{hand.thing()};
        if (!packet.is_taking()) {
            if (holds(who, side, thing)) {
                world_.let_go_after(who, side, loose::LooseWire::read(hand));
            }
        } else if (world_.take(who, side, thing)) {
            world_.wish(who, side, loose::LooseWire::read(hand));
        } else {
            const auto* hold = world_.hold_of(thing);
            guest.answers.push_back(hold != nullptr ? HolderNews::row_of(*hold)
                                                    : HolderNews::nobody_has(thing));
        }
    }

    void handle(PlayerId who, const packets::VWLooseHandsPacket& packet) {
        for (const auto& hand : packet.hands()) {
            const auto side = loose::Hand{hand.hand()};
            if (holds(who, side, physics::BodyId{hand.thing()}) && guests_[who].is_new(hand)) {
                world_.wish(who, side, loose::LooseWire::read(hand));
            }
        }
    }

    /// What they held falls.
    void leave(PlayerId who) {
        world_.leave(who);
        guests_.erase(who);
    }

    /// For a tick of the world. `tick` counts up by one each time.
    template <typename Transport>
    void step(Transport& transport, std::span<const Guest> guests, std::uint32_t tick) {
        for (const auto& guest : guests) {
            world_.stand(guest.who, guest.feet);
        }
        world_.tick();
        holders_.look(world_.holds());
        for (const auto& guest : guests) {
            auto& known = guests_[guest.who];
            known.news.look(world_.state(), guest.feet, tick);
            tell_surely(transport, guest, known, tick);
            tell_quickly(transport, guest, known, tick);
        }
    }

    [[nodiscard]] loose::LooseWorld<Ground>& world() { return world_; }
    /// Puts another land in the physics world's place, as when the store is given after the
    /// desk is made. The new land takes the old one's number.
    void set_ground(Ground ground) { world_.set_ground(std::move(ground)); }

private:
    struct Known {
        loose::LooseNews news;
        std::vector<wire::LooseHolder> answers;
        std::array<std::uint32_t, 2> counts{};

        /// False for what came later than something newer.
        [[nodiscard]] bool is_new(const wire::LooseHand& hand) {
            auto& count = counts[hand.hand()];
            if (static_cast<std::int32_t>(hand.count() - count) <= 0) {
                return false;
            }
            count = hand.count();
            return true;
        }
    };

    [[nodiscard]] bool holds(PlayerId who, loose::Hand side, physics::BodyId thing) const {
        const auto* hold = world_.hold_of(thing);
        return hold != nullptr && hold->who == who && hold->hand == side;
    }

    template <typename Transport>
    void tell_surely(Transport& transport, const Guest& guest, Known& known, std::uint32_t tick) {
        packets::VWLooseNewsPacket::News news{
            .server_tick = tick, .things = {}, .holders = std::exchange(known.answers, {}), .gone = {}};
        for (const auto& holder : holders_.changed()) {
            if (known.news.knows(physics::BodyId{holder.thing()})) {
                news.holders.push_back(holder);
            }
        }
        for (const auto& view : known.news.exact()) {
            news.things.push_back(loose::LooseWire::write(view));
            if (const auto* hold = world_.hold_of(view.card.body)) {
                news.holders.push_back(HolderNews::row_of(*hold));
            }
        }
        for (const auto thing : known.news.gone()) {
            news.gone.push_back(static_cast<std::uint32_t>(thing));
        }
        if (!news.is_empty()) {
            transport.send(guest.peer, packets::VWLooseNewsPacket{std::move(news)});
        }
    }

    template <typename Transport>
    void tell_quickly(Transport& transport, const Guest& guest, const Known& known,
                      std::uint32_t tick) {
        std::vector<wire::LooseMove> moves;
        for (const auto& view : known.news.moves()) {
            const bool is_held = world_.hold_of(view.card.body) != nullptr;
            if (const auto move = loose::LooseMoveWire::write(view, guest.feet, is_held)) {
                moves.push_back(*move);
            }
        }
        if (!moves.empty()) {
            transport.send(guest.peer,
                           packets::VWLooseMovesPacket{tick, guest.feet, std::move(moves)});
        }
    }

    loose::LooseWorld<Ground> world_;
    HolderNews holders_;
    std::unordered_map<PlayerId, Known> guests_;
};

}  // namespace vw::server
