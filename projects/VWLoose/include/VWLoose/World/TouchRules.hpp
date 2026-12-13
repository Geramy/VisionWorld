#pragma once

#include <VWLoose/Things/LooseCatalogue.hpp>
#include <VWPhysics/Registry/ITouchFilter.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace vw::loose {

/// People never touch each other, and what somebody holds or has just thrown does not touch
/// them, or it would jump away from their own body.
class TouchRules : public physics::ITouchFilter<TouchRules> {
public:
    static constexpr physics::PartId kId{30};
    static constexpr std::uint32_t kForAsLongAsHeld = 0xFFFF'FFFF;

    /// `thing` passes through the body `person` until `last_tick`.
    void excuse(physics::BodyId thing, physics::BodyId person, std::uint32_t last_tick) {
        excused_[thing] = {person, last_tick};
    }
    void forget(physics::BodyId thing) { excused_.erase(thing); }
    /// The things whose time is over. They have to be asked about again.
    [[nodiscard]] std::vector<physics::BodyId> over(std::uint32_t tick);

private:
    friend class physics::ITouchFilter<TouchRules>;

    struct Excuse {
        physics::BodyId person{};
        std::uint32_t last_tick = 0;
    };

    [[nodiscard]] bool do_may_touch(const physics::BodyCard& a, const physics::BodyCard& b) const;
    [[nodiscard]] bool is_excused(physics::BodyId thing, physics::BodyId person) const;

    std::unordered_map<physics::BodyId, Excuse> excused_;
};

}  // namespace vw::loose
