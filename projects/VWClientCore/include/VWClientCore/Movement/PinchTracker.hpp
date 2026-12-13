#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// The hand that the player walks with. The other one clicks. With None both only click, as
/// those do who walk with keys.
enum class WalkingWith { Left, Right, Either, None };

/// News about one pinch, as the system reports it.
struct PinchUpdate {
    std::int64_t id = 0;
    Hand hand = Hand::Unknown;
    bool is_held = false;
    double seconds = 0.0;
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    std::optional<Ray> ray{};
};

/// Tells the hand that walks from the other one. Where the system names hands, one without
/// a name only clicks, until it is named. Where it never does, every hand does both.
class PinchTracker {
public:
    /// The system may report the release of one hand only when the other lets go
    /// too. A hand with no news for this long, while the other has some, let go.
    static constexpr double kSilentSeconds = 0.25;

    explicit PinchTracker(WalkingWith walking_with) : walking_with_(walking_with) {}

    const HeldPinches& update(const PinchUpdate& update);

    /// Pinches that are held already stay what they are.
    void walk_with(WalkingWith hand) { walking_with_ = hand; }

private:
    struct Source {
        std::int64_t id = 0;
        double heard_at = 0.0;
    };

    [[nodiscard]] bool walks(const PinchUpdate& update) const;
    [[nodiscard]] PinchUse use_of(Hand hand) const;
    /// Forgets a pinch whose hand turns out to have another use, so that it begins anew.
    void learn_hand(const PinchUpdate& update);
    [[nodiscard]] bool has_room_for(const PinchUpdate& update) const;
    void drop_silent(double seconds);

    WalkingWith walking_with_;
    /// Whether the system has ever named a hand.
    bool names_hands_ = false;
    HeldPinches held_;
    Source walking_;
    Source other_;
    std::uint32_t count_ = 0;
};

}  // namespace vw::client
