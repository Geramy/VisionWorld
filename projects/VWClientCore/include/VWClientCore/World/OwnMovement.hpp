#pragma once

#include <VWSchemas/movement/Avatars_generated.h>
#include <VWSchemas/movement/Move_generated.h>

#include <cstdint>
#include <optional>

namespace vw::client {

/// Where this player believes they are. They move at once, without waiting for
/// the server, and go back if the server keeps disagreeing.
class OwnMovement {
public:
    /// Moves the server may leave unconfirmed, for delay and lost packets: one
    /// second at 30 moves a second.
    static constexpr std::uint32_t kMaxUnconfirmedMoves = 30;

    /// Pictures of the server in a row that may confirm nothing new: one second too. After
    /// a break of the connection many moves are unconfirmed, though the server would
    /// accept the next one.
    static constexpr std::uint32_t kMaxPicturesWithoutNews = 30;

    explicit OwnMovement(const wire::WorldPosition& start, float yaw = 0.0F)
        : position_(start), yaw_(yaw) {}

    /// Moves by `offset` metres over `seconds`, and returns what to tell the server.
    /// Without a `yaw` the player faces the way they go.
    [[nodiscard]] wire::Move move_by(const wire::Vec3& offset, float seconds,
                                     std::uint32_t client_time_ms,
                                     std::optional<float> yaw = std::nullopt);

    /// Takes the server's view of this player. True when it moved them back.
    bool reconcile(const wire::AvatarState& from_server);

    /// The server has put the player somewhere else.
    void put_at(const wire::WorldPosition& position);

    [[nodiscard]] const wire::WorldPosition& position() const { return position_; }
    /// Which way they look: 0 is towards -z, and it grows to the left.
    [[nodiscard]] float yaw() const { return yaw_; }
    /// Of the last move.
    [[nodiscard]] std::uint32_t sequence() const { return sequence_; }

private:
    wire::WorldPosition position_;
    std::uint32_t sequence_ = 0;
    /// Earlier moves say nothing about the place the server put the player.
    std::uint32_t corrected_at_ = 0;
    std::uint32_t confirmed_ = 0;
    std::uint32_t pictures_without_news_ = 0;
    float yaw_;
};

}  // namespace vw::client
