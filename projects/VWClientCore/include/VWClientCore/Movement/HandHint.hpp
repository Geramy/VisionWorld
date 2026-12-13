#pragma once

#include <VWClientCore/Movement/PinchTracker.hpp>

#include <cstdint>
#include <string>

namespace vw::client {

/// Tells players what to do who hold a pinch to walk, when nobody knows which hand it is.
/// Such a pinch never walks, as it may be the hand that chooses.
class HandHint {
public:
    static constexpr double kHeldSeconds = 0.5;

    void update(const HeldPinches& held, WalkingWith walking_with, bool is_tracking, double seconds);

    /// Empty when there is nothing to say. Each pinch gets one hint.
    [[nodiscard]] std::string take();

private:
    std::uint32_t pinch_ = 0;
    double began_at_ = 0.0;
    bool is_told_ = false;
    std::string words_;
};

}  // namespace vw::client
