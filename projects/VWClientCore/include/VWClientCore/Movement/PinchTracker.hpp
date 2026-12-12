#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

enum class Hand { Unknown, Left, Right };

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

/// Tells the hand that walks from the other one.
class PinchTracker {
public:
    /// The system may report the release of one hand only when the other lets go
    /// too. A hand with no news for this long, while the other has some, let go.
    static constexpr double kSilentSeconds = 0.25;

    explicit PinchTracker(Hand walking_hand) : walking_hand_(walking_hand) {}

    const HeldPinches& update(const PinchUpdate& update);

    /// Changes the hand that walks. Both hands must pinch anew to count.
    const HeldPinches& walk_with(Hand hand);

private:
    struct Source {
        std::int64_t id = 0;
        double heard_at = 0.0;
    };

    [[nodiscard]] bool walks(const PinchUpdate& update) const;

    Hand walking_hand_;
    HeldPinches held_;
    Source walking_;
    Source other_;
    std::uint32_t count_ = 0;
};

}  // namespace vw::client
