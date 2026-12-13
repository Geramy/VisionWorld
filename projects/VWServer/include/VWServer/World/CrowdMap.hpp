#pragma once

#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Core/SpaceCell.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace vw::server {

/// Where everybody stands, so that finding who is within a few steps of a place looks at
/// nobody else.
class CrowdMap {
public:
    struct Person {
        PlayerId player;
        wire::WorldPosition position;
        float scale;
    };

    /// For someone who is new or has moved.
    void put(const PlayerSession& session);
    void remove(const PlayerSession& session);

    /// Everybody closer than `metres` to `place` as seen from above, unless they are high up in
    /// the air or far below.
    [[nodiscard]] std::vector<Person> near(const wire::WorldPosition& place, float metres) const;

    /// At least as large as everybody who is or was here.
    [[nodiscard]] float largest_scale() const { return largest_scale_; }

private:
    using Cell = SpaceCell<4>;

    /// Whoever jumps is still in the way.
    static constexpr float kJumpMetres = 4.0F;

    std::map<Cell, std::vector<Person>> cells_;
    std::map<PlayerId, Cell> cell_by_player_;
    float largest_scale_ = 1.0F;
};

}  // namespace vw::server
