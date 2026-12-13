#pragma once

#include <VWPhysics/Backends/Harvest.hpp>
#include <VWPhysics/Solver/Touch.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::physics {

/// Finds out what hangs together. Things are given as motions, 0 for what never moves. What
/// cannot be pushed connects nothing: two boxes on one table are two groups.
class Grouper {
public:
    /// Begins anew with motions 1 to `count`.
    void clear(std::size_t count);
    void add(const Touch& touch) { touches_.push_back(touch); }
    /// Calls `look(share, touches)` for pieces of `units`, on several threads, to add what
    /// there is at the end of `touches`.
    template <typename Look>
    void gather(const SpareThreads& threads, std::size_t units, const Look& look) {
        harvest_.gather(threads, units, touches_, look);
    }
    /// Sorts the touches by groups and these by their lowest motion. Within a group touches
    /// keep the order in which they came. Every motion with `is_free` is in one group, be it
    /// alone without a touch.
    void finish(std::span<const std::uint8_t> is_free);

    [[nodiscard]] std::span<const Touch> touches() const { return sorted_; }
    [[nodiscard]] std::span<const std::uint32_t> members() const { return members_; }
    /// Those with touches come first.
    [[nodiscard]] std::span<const Group> groups() const { return groups_; }
    [[nodiscard]] std::span<const Group> touching() const { return groups().first(touching_); }

private:
    [[nodiscard]] std::uint32_t root_of(std::uint32_t motion);
    void join_what_touches();
    void number_groups(std::span<const std::uint8_t> is_free);

    std::vector<std::uint32_t> parents_;
    std::vector<Touch> touches_;
    Harvest<Touch> harvest_;
    std::vector<Touch> sorted_;
    std::vector<std::uint32_t> members_;
    std::vector<Group> groups_;
    /// For each root how many touches it has, and later the number of its group.
    std::vector<std::uint32_t> numbers_;
    std::size_t touching_ = 0;
};

}  // namespace vw::physics
