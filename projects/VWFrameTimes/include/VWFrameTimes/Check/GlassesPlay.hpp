#pragma once

#include <VWClient/Render/PeoplePass.hpp>
#include <VWClient/Render/PlacedAvatar.hpp>

#include <optional>

namespace vw::frame_times {

/// The right hand goes to the face, takes the glasses down, brings them back and lets go of them.
class GlassesPlay {
public:
    static constexpr double kSeconds = 6.0;

    /// What `person` does at a moment from 0 to kSeconds. Moments come one after the other.
    void pose(client::PlacedAvatar& person, double moment) const;
    /// After the frame of that moment was prepared: whether the glasses change hands.
    void watch(const client::PeoplePass& pass, PlayerId player, double moment);

private:
    std::optional<client::Hanging> hanging_;
};

}  // namespace vw::frame_times
