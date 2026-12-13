#pragma once

#include <VWPhysics/Bodies/BodyTable.hpp>
#include <VWPhysics/Broadphase/PairBook.hpp>
#include <VWPhysics/Core/Pool.hpp>

#include <cstdint>
#include <vector>

namespace vw::physics {

/// What fell asleep together wakes together. Its pairs rest here meanwhile, so that no step
/// has to look at them.
class Sleepers {
public:
    [[nodiscard]] std::uint32_t new_group() { return groups_.take(); }
    void add(std::uint32_t group, BodyTable& table, std::uint32_t slot);
    void add(std::uint32_t group, const Pair& pair);

    /// Wakes everything that sleeps with `slot`. Adds it to `woken` and its pairs to
    /// `pairs`.
    void wake(BodyTable& table, std::uint32_t slot, std::vector<std::uint32_t>& woken,
              std::vector<Pair>& pairs);

private:
    static constexpr std::uint32_t kNone = 0xFFFF'FFFF;

    struct Group {
        std::uint32_t first_member = kNone;
        std::uint32_t first_pair = kNone;
    };
    struct Resting {
        Pair pair;
        std::uint32_t next = kNone;
    };

    Pool<Group> groups_;
    Pool<Resting> pairs_;
};

}  // namespace vw::physics
