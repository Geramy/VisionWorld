#pragma once

#include <VWPhysics/Broadphase/Bounds.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::physics {

/// Finds what is near something: boxes in boxes in boxes. Things that lie still cost nothing.
/// New ones go where they enlarge the boxes least, and branches are turned around when that
/// makes boxes smaller, after Kopta and others, Fast, Effective BVH Updates for Animated
/// Scenes (2012). A box that changes stays in its place until it has left the one with
/// which it was hung in. To leave it there for good would ruin the tree in minutes.
class BoundsTree {
public:
    static constexpr std::uint32_t kNone = 0xFFFF'FFFF;

    /// Returns the number of the leaf that now stands for `owner`.
    [[nodiscard]] std::uint32_t add(const Bounds& bounds, std::uint32_t owner);
    void remove(std::uint32_t leaf);
    void move(std::uint32_t leaf, const Bounds& bounds);

    [[nodiscard]] const Bounds& bounds_of(std::uint32_t leaf) const { return nodes_[leaf].bounds; }

    /// Calls `found(owner)` for everything whose box meets `bounds`, in no special order.
    template <typename Found>
    void each_meeting(const Bounds& bounds, Found&& found) const {
        each_where([&bounds](const Bounds& box) { return bounds.meets(box); }, found);
    }

    /// The same for boxes of which `may_meet(box)` is true. It has to be true for every box
    /// around one for which it is.
    template <typename MayMeet, typename Found>
    void each_where(MayMeet&& may_meet, Found&& found) const {
        if (root_ == kNone || !may_meet(nodes_[root_].bounds)) {
            return;
        }
        std::array<std::uint32_t, kDeepest> open;
        std::size_t count = 0;
        open[count++] = root_;
        while (count > 0) {
            const auto& node = nodes_[open[--count]];
            if (node.is_leaf()) {
                found(node.owner);
                continue;
            }
            for (const auto child : node.children) {
                if (count < kDeepest && may_meet(nodes_[child].bounds)) {
                    open[count++] = child;
                }
            }
        }
    }

    struct Node {
        Bounds bounds;
        std::uint32_t parent = kNone;
        std::array<std::uint32_t, 2> children{kNone, kNone};
        std::uint32_t owner = kNone;

        [[nodiscard]] bool is_leaf() const { return children[0] == kNone; }
    };
    /// For a back end that walks through the tree itself. Some nodes are out of use.
    [[nodiscard]] std::span<const Node> nodes() const { return nodes_; }
    /// kNone while the tree is empty.
    [[nodiscard]] std::uint32_t root() const { return root_; }

private:
    /// Trees stay far below this, because branches are turned around.
    static constexpr std::size_t kDeepest = 256;

    [[nodiscard]] std::uint32_t take_node();
    void hang_in(std::uint32_t leaf);
    void take_out(std::uint32_t leaf);
    [[nodiscard]] std::uint32_t best_neighbour(const Bounds& bounds) const;
    [[nodiscard]] Bounds around_children(std::uint32_t node) const;
    void refit_from(std::uint32_t node);
    void grow_or_shrink_from(std::uint32_t node);
    void turn_branches(std::uint32_t node);
    void replace_child(std::uint32_t parent, std::uint32_t before, std::uint32_t after);

    std::vector<Node> nodes_;
    /// The box with which each leaf was last hung in.
    std::vector<Bounds> homes_;
    std::vector<std::uint32_t> free_;
    std::uint32_t root_ = kNone;
};

}  // namespace vw::physics
