#pragma once

#include <VWServer/World/PlayerSession.hpp>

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

    /// Everybody closer than `metres` to `place`, as seen from above.
    [[nodiscard]] std::vector<Person> near(const wire::WorldPosition& place, float metres) const;

    /// At least as large as everybody who is or was here.
    [[nodiscard]] float largest_scale() const { return largest_scale_; }

private:
    static constexpr float kCellMetres = 4.0F;

    /// Squares of the ground, counted from the world's origin.
    using Cell = std::pair<std::int64_t, std::int64_t>;

    [[nodiscard]] static Cell cell_of(const wire::WorldPosition& position);

    std::map<Cell, std::vector<Person>> cells_;
    std::map<PlayerId, Cell> cell_by_player_;
    float largest_scale_ = 1.0F;
};

}  // namespace vw::server
