#pragma once

#include <VWLoose/Holding/Hold.hpp>

#include <optional>
#include <span>
#include <vector>

namespace vw::loose {

/// Who holds what. Each hand has one thing at most and each thing is in one hand at most.
class HoldBook {
public:
    /// False when the hand is full or somebody has the thing.
    [[nodiscard]] bool take(const Hold& hold);
    /// What the hand held.
    std::optional<Hold> let_go(PlayerId who, Hand hand);
    std::optional<Hold> let_go(physics::BodyId thing);

    [[nodiscard]] Hold* find(PlayerId who, Hand hand);
    [[nodiscard]] const Hold* find(physics::BodyId thing) const;
    [[nodiscard]] std::span<Hold> all() { return holds_; }
    [[nodiscard]] std::span<const Hold> all() const { return holds_; }

private:
    std::optional<Hold> give_back(const Hold* hold);

    /// In the order of the things, so that every machine goes through them alike.
    std::vector<Hold> holds_;
};

}  // namespace vw::loose
