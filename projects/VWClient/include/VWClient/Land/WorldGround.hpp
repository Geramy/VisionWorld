#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Land/FarLand.hpp>
#include <VWClient/Terrain/PreviewGround.hpp>

#include <cstdint>
#include <memory>

namespace vw::client {

/// The ground that is drawn: the app's own land until the server's has arrived around the
/// player, and the server's from then on, also while the connection is lost. Before any is
/// there, the player is in the dark.
class WorldGround : public IGround<WorldGround> {
public:
    WorldGround() = default;

    /// Hands over newer land. It is shown as soon as it reaches all around (x, z).
    void offer(std::shared_ptr<const DrawnLand> land) { waiting_ = std::move(land); }

    /// Hands over newer land that is only seen from afar.
    void offer(std::shared_ptr<const FarLand> land) {
        far_ = std::move(land);
        ++land_number_;
    }

    /// Goes to the place of another visit. Its land is shown once it has arrived.
    void leave_for(std::uint32_t visit) {
        visit_ = visit;
        shown_ = nullptr;
        ++land_number_;
    }

    /// Call once a frame with the player's place. True when the player now stands on
    /// other land than before.
    bool update(float x, float z);

    /// The server's land or the app's own. Null while there is none.
    [[nodiscard]] const DrawnLand* server_land() const { return shown_.get(); }

    /// Null before any has arrived.
    [[nodiscard]] const FarLand* far_land() const { return far_.get(); }

    /// Counts up whenever server_land() or far_land() changes.
    [[nodiscard]] std::uint64_t land_number() const { return land_number_; }

private:
    friend IGround<WorldGround>;

    [[nodiscard]] GroundPoint do_at(float x, float z) const {
        return shown_ ? shown_->ground.at(x, z) : built_in_.at(x, z);
    }
    [[nodiscard]] float do_sea_level() const {
        return shown_ ? shown_->ground.sea_level() : built_in_.sea_level();
    }
    [[nodiscard]] float do_water_at(float x, float z) const {
        return shown_ ? shown_->ground.water_at(x, z) : built_in_.water_at(x, z);
    }

    std::uint32_t visit_ = 0;
    std::uint64_t land_number_ = 1;
    PreviewGround built_in_;
    std::shared_ptr<const DrawnLand> shown_;
    std::shared_ptr<const DrawnLand> waiting_;
    std::shared_ptr<const FarLand> far_;
};

}  // namespace vw::client
