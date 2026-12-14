#pragma once

#include <VWSchemas/movement/Avatars_generated.h>
#include <VWSchemas/movement/Move_generated.h>
#include <VWServer/World/Footing.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>

namespace vw::server {

/// One player who has joined, and where the server says they are.
class PlayerSession {
public:
    using Look = std::shared_ptr<const avatar::AvatarLook>;

    PlayerSession(PlayerId player, PeerId peer, std::string display_name,
                  const wire::WorldPosition& spawn, TimePoint now, std::size_t slot = 0, PlayerId creator = {});

    [[nodiscard]] PlayerId player() const { return player_; }
    [[nodiscard]] PlayerId creator() const { return creator_; }
    [[nodiscard]] bool is_companion() const { return creator_ != PlayerId{}; }
    [[nodiscard]] PeerId peer() const { return peer_; }
    /// A small number that no one else in the world has at the same time.
    [[nodiscard]] std::size_t slot() const { return slot_; }
    [[nodiscard]] const std::string& display_name() const { return display_name_; }
    /// Nobody for a guest, who did not prove who they are.
    [[nodiscard]] PersonId person() const { return person_; }
    void set_person(PersonId person) { person_ = person; }
    /// Null for someone who has not chosen.
    [[nodiscard]] const Look& look() const { return look_; }
    /// Higher than for every look that anyone in the world put on before.
    [[nodiscard]] std::uint64_t look_number() const { return look_number_; }
    void set_look(Look look, std::uint64_t number) {
        look_ = std::move(look);
        look_number_ = number;
    }
    [[nodiscard]] const wire::AvatarState& avatar() const { return avatar_; }
    [[nodiscard]] TimePoint last_moved_at() const { return last_moved_at_; }
    [[nodiscard]] TimePoint last_heard_at() const { return last_heard_at_; }

    void heard_at(TimePoint now) { last_heard_at_ = now; }

    /// True when `sequence` is newer than the last accepted move. Moves can
    /// arrive late or twice.
    [[nodiscard]] bool is_newer(std::uint32_t sequence) const;

    /// How far the player could have gone at the time of the last move, in metres, beyond
    /// where they went.
    [[nodiscard]] float travel_budget() const { return travel_budget_; }

    /// Stands the player somewhere by the server's own decision. Moves up to `sequence`
    /// are about the old place and no longer count.
    void put_at(const wire::WorldPosition& position, std::uint32_t sequence, TimePoint now);

    /// Turns a newcomer before they have moved.
    void face(float yaw);

    [[nodiscard]] const Footing& footing() const { return footing_; }
    void set_footing(const Footing& footing) { footing_ = footing; }

    /// Where they last stood in nothing that people built. See ThingWalls.
    [[nodiscard]] const wire::WorldPosition& came_from() const { return came_from_; }
    void came_from(const wire::WorldPosition& place) { came_from_ = place; }

    [[nodiscard]] TimePoint may_travel_at() const { return may_travel_at_; }
    void wait_to_travel_until(TimePoint time) { may_travel_at_ = time; }

    void accept(const wire::Move& move, TimePoint now, float travel_budget = 0.0F);

private:
    PlayerId player_;
    PlayerId creator_;
    PeerId peer_;
    std::size_t slot_;
    std::string display_name_;
    PersonId person_{};
    Look look_{};
    std::uint64_t look_number_ = 0;
    wire::AvatarState avatar_;
    TimePoint last_moved_at_;
    float travel_budget_ = 0.0F;
    Footing footing_;
    wire::WorldPosition came_from_;
    TimePoint may_travel_at_{};
    TimePoint last_heard_at_;
};

}  // namespace vw::server
