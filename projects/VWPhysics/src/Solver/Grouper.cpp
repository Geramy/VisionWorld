#include <VWPhysics/Solver/Grouper.hpp>

#include <numeric>

namespace vw::physics {

void Grouper::clear(std::size_t count) {
    parents_.resize(count + 1);
    std::iota(parents_.begin(), parents_.end(), 0U);
    touches_.clear();
}

std::uint32_t Grouper::root_of(std::uint32_t motion) {
    while (parents_[motion] != motion) {
        parents_[motion] = parents_[parents_[motion]];
        motion = parents_[motion];
    }
    return motion;
}

void Grouper::join_what_touches() {
    for (const auto& touch : touches_) {
        if (!touch.is_a_free || !touch.is_b_free) {
            continue;
        }
        const auto a = root_of(touch.a);
        const auto b = root_of(touch.b);
        // The lowest one leads, so that the order of the groups is the same everywhere.
        if (a < b) {
            parents_[b] = a;
        } else {
            parents_[a] = b;
        }
    }
    // Nobody has a parent above itself, so one way up is enough for all to know their root.
    for (auto& parent : parents_) {
        parent = parents_[parent];
    }
}

void Grouper::finish(std::span<const std::uint8_t> is_free) {
    join_what_touches();
    const auto count = parents_.size();
    const auto root_of_touch = [this](const Touch& touch) {
        return parents_[touch.is_a_free ? touch.a : touch.b];
    };
    numbers_.assign(count, 0);
    for (const auto& touch : touches_) {
        ++numbers_[root_of_touch(touch)];
    }

    // First the groups with touches, then the others, each time by their lowest member.
    groups_.clear();
    std::uint32_t touches_before = 0;
    for (const bool has_touches : {true, false}) {
        for (std::uint32_t motion = 1; motion < count; ++motion) {
            const bool is_root = is_free[motion] != 0 && parents_[motion] == motion;
            const auto own = numbers_[motion];
            if (is_root && has_touches == (own > 0)) {
                groups_.push_back({touches_before, touches_before, 0, 0});
                touches_before += has_touches ? own : 0;
            }
        }
        if (has_touches) {
            touching_ = groups_.size();
        }
    }
    number_groups(is_free);

    sorted_.resize(touches_.size());
    for (const auto& touch : touches_) {
        auto& group = groups_[numbers_[root_of_touch(touch)]];
        sorted_[group.last_touch++] = touch;
    }
    for (std::uint32_t motion = 1; motion < count; ++motion) {
        if (is_free[motion] != 0) {
            ++groups_[numbers_[parents_[motion]]].last_member;
        }
    }
    std::uint32_t members_before = 0;
    for (auto& group : groups_) {
        const auto size = group.last_member;
        group.first_member = members_before;
        group.last_member = members_before;
        members_before += size;
    }
    members_.resize(members_before);
    for (std::uint32_t motion = 1; motion < count; ++motion) {
        if (is_free[motion] != 0) {
            members_[groups_[numbers_[parents_[motion]]].last_member++] = motion;
        }
    }
}

/// Turns the count of touches of each root into the number of its group.
void Grouper::number_groups(std::span<const std::uint8_t> is_free) {
    std::uint32_t with = 0;
    auto without = static_cast<std::uint32_t>(touching_);
    for (std::uint32_t motion = 1; motion < parents_.size(); ++motion) {
        if (is_free[motion] != 0 && parents_[motion] == motion) {
            numbers_[motion] = numbers_[motion] > 0 ? with++ : without++;
        }
    }
}

}  // namespace vw::physics
