#include <VWPhysics/Broadphase/BoundsTree.hpp>

namespace vw::physics {

std::uint32_t BoundsTree::take_node() {
    if (!free_.empty()) {
        const auto node = free_.back();
        free_.pop_back();
        nodes_[node] = {};
        return node;
    }
    nodes_.emplace_back();
    homes_.emplace_back();
    return static_cast<std::uint32_t>(nodes_.size() - 1);
}

std::uint32_t BoundsTree::add(const Bounds& bounds, std::uint32_t owner) {
    const auto leaf = take_node();
    nodes_[leaf].bounds = bounds;
    nodes_[leaf].owner = owner;
    hang_in(leaf);
    return leaf;
}

void BoundsTree::remove(std::uint32_t leaf) {
    take_out(leaf);
    free_.push_back(leaf);
}

void BoundsTree::move(std::uint32_t leaf, const Bounds& bounds) {
    if (bounds.meets(homes_[leaf])) {
        nodes_[leaf].bounds = bounds;
        grow_or_shrink_from(nodes_[leaf].parent);
        return;
    }
    take_out(leaf);
    nodes_[leaf].bounds = bounds;
    hang_in(leaf);
}

Bounds BoundsTree::around_children(std::uint32_t node) const {
    const auto& children = nodes_[node].children;
    return nodes_[children[0]].bounds.joined(nodes_[children[1]].bounds);
}

void BoundsTree::replace_child(std::uint32_t parent, std::uint32_t before, std::uint32_t after) {
    if (parent == kNone) {
        root_ = after;
    } else {
        auto& children = nodes_[parent].children;
        children[children[0] == before ? 0 : 1] = after;
    }
    nodes_[after].parent = parent;
}

/// Goes down to where a new leaf enlarges the boxes on its way least.
std::uint32_t BoundsTree::best_neighbour(const Bounds& bounds) const {
    auto now = root_;
    while (!nodes_[now].is_leaf()) {
        const auto& node = nodes_[now];
        const auto joined = node.bounds.joined(bounds).surface();
        const auto here = 2.0F * joined;
        const auto more_above = 2.0F * (joined - node.bounds.surface());
        const auto below = [&](std::uint32_t child) {
            const auto& box = nodes_[child].bounds;
            const auto with = box.joined(bounds).surface();
            return more_above + (nodes_[child].is_leaf() ? with : with - box.surface());
        };
        const auto left = below(node.children[0]);
        const auto right = below(node.children[1]);
        if (here < left && here < right) {
            break;
        }
        now = node.children[left <= right ? 0 : 1];
    }
    return now;
}

void BoundsTree::hang_in(std::uint32_t leaf) {
    homes_[leaf] = nodes_[leaf].bounds;
    if (root_ == kNone) {
        root_ = leaf;
        nodes_[leaf].parent = kNone;
        return;
    }
    const auto neighbour = best_neighbour(nodes_[leaf].bounds);
    const auto parent = take_node();
    const auto above = nodes_[neighbour].parent;
    replace_child(above, neighbour, parent);
    nodes_[parent].children = {neighbour, leaf};
    nodes_[neighbour].parent = parent;
    nodes_[leaf].parent = parent;
    refit_from(parent);
}

void BoundsTree::take_out(std::uint32_t leaf) {
    const auto parent = nodes_[leaf].parent;
    if (parent == kNone) {
        root_ = kNone;
        return;
    }
    const auto& children = nodes_[parent].children;
    const auto neighbour = children[children[0] == leaf ? 1 : 0];
    const auto above = nodes_[parent].parent;
    replace_child(above, parent, neighbour);
    free_.push_back(parent);
    if (above != kNone) {
        refit_from(above);
    }
}

void BoundsTree::refit_from(std::uint32_t node) {
    while (node != kNone) {
        nodes_[node].bounds = around_children(node);
        turn_branches(node);
        node = nodes_[node].parent;
    }
}

/// Further up nothing changes once a box stays as it was.
void BoundsTree::grow_or_shrink_from(std::uint32_t node) {
    while (node != kNone) {
        const auto bounds = around_children(node);
        if (bounds == nodes_[node].bounds) {
            return;
        }
        nodes_[node].bounds = bounds;
        node = nodes_[node].parent;
    }
}

/// Exchanges a child with a grandchild on the other side when that makes the box between
/// them smaller.
void BoundsTree::turn_branches(std::uint32_t node) {
    float most_saved = 0.0F;
    std::size_t best_side = 0;
    std::size_t best_grandchild = 2;
    const auto children = nodes_[node].children;
    for (std::size_t side = 0; side < 2; ++side) {
        const auto& inner = nodes_[children[1 - side]];
        if (inner.is_leaf()) {
            continue;
        }
        const auto& moving = nodes_[children[side]].bounds;
        for (std::size_t i = 0; i < 2; ++i) {
            const auto& staying = nodes_[inner.children[1 - i]].bounds;
            const auto saved = inner.bounds.surface() - moving.joined(staying).surface();
            if (saved > most_saved) {
                most_saved = saved;
                best_side = side;
                best_grandchild = i;
            }
        }
    }
    if (best_grandchild == 2) {
        return;
    }
    const auto down = children[best_side];
    const auto inner = children[1 - best_side];
    const auto up = nodes_[inner].children[best_grandchild];
    nodes_[node].children[best_side] = up;
    nodes_[up].parent = node;
    nodes_[inner].children[best_grandchild] = down;
    nodes_[down].parent = inner;
    nodes_[inner].bounds = around_children(inner);
}

}  // namespace vw::physics
