#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Options/OptionsLink.hpp>
#include <VWClientCore/Things/ThingDesk.hpp>

namespace vw::client {

/// Lets the player build during a visit: with the options of what they look at, and with the
/// shapes that they pick on the page of the hammer.
class BuildPlay {
public:
    /// All must outlive this.
    BuildPlay(HandReader& hands, OptionsLink& options, ThingsLink& things);

    /// Call it once a frame, before options and walking read the hands. Nobody holds anything
    /// `is_paused`, as while a page of the menu is open.
    void update(const ThingDesk::Scene& scene, const WorldGround& ground, bool is_paused,
                float seconds);

    /// What people built around the player, as they see it now.
    [[nodiscard]] const ThingsMoment& things() const { return desk_.moment(); }

private:
    /// Near enough to look at from above, and not in the way.
    static constexpr float kAheadMetres = 3.0F;

    [[nodiscard]] static wire::WorldPosition ahead(const ThingDesk::Scene& scene,
                                                   const WorldGround& ground);

    HandReader& hands_;
    OptionsLink& options_;
    ThingDesk desk_;
};

}  // namespace vw::client
