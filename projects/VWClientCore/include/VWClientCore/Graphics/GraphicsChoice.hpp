#pragma once

#include <VWClientCore/Graphics/GraphicsKind.hpp>

#include <algorithm>
#include <array>

namespace vw::client {

/// How finely a player wants each kind of thing to be drawn. It stays on the device. The numbers
/// are here, so that there is one place to see what a step means.
class GraphicsChoice {
public:
    /// What the headset, phones and tablets start with.
    constexpr GraphicsChoice() { steps_.fill(GraphicsStep::Usual); }

    /// A Mac has the memory for the largest pictures of people.
    [[nodiscard]] static constexpr GraphicsChoice for_mac() {
        return GraphicsChoice{}.with(GraphicsKind::People, GraphicsStep::High);
    }

    /// The finest step of a kind that can still be told from the one below it.
    [[nodiscard]] static constexpr GraphicsStep finest(GraphicsKind kind) {
        switch (kind) {
            case GraphicsKind::Sky:
            case GraphicsKind::Shadows: return GraphicsStep::Usual;
            case GraphicsKind::Sharpness: return GraphicsStep::Highest;
            default: return GraphicsStep::High;
        }
    }

    [[nodiscard]] constexpr GraphicsStep step(GraphicsKind kind) const { return steps_[static_cast<std::size_t>(kind)]; }
    /// No finer than finest().
    [[nodiscard]] constexpr GraphicsChoice with(GraphicsKind kind, GraphicsStep step) const {
        auto changed = *this;
        changed.steps_[static_cast<std::size_t>(kind)] = std::min(step, finest(kind));
        return changed;
    }

    /// One step plainer in all that is finer than `usual`, or in everything when nothing is.
    [[nodiscard]] constexpr GraphicsChoice one_step_lower(const GraphicsChoice& usual) const {
        auto lower = *this;
        for (std::size_t kind = 0; kind < kGraphicsKinds; ++kind) {
            if (steps_[kind] > usual.steps_[kind]) {
                lower.steps_[kind] = below(steps_[kind]);
            }
        }
        if (lower == *this) {
            std::ranges::transform(steps_, lower.steps_.begin(), below);
        }
        return lower;
    }

    /// The side of the largest picture on a person, in pixels.
    [[nodiscard]] constexpr int person_picture() const { return of(GraphicsKind::People, std::array{512, 1024, 2048, 2048}); }
    /// Points along a side of a tile of KeptGround.
    [[nodiscard]] constexpr int ground_points() const { return of(GraphicsKind::Ground, std::array{32, 64, 64, 64}); }
    /// The ground is read as if pixels were this many times wider than usual.
    [[nodiscard]] constexpr float ground_blur() const { return of(GraphicsKind::Ground, std::array{1.5F, 1.0F, 0.67F, 0.67F}); }
    /// How many times the ground is read for a pixel that looks along it, at most.
    [[nodiscard]] constexpr int ground_reads() const { return of(GraphicsKind::Ground, std::array{1, 4, 16, 16}); }
    [[nodiscard]] constexpr bool has_shadows() const { return step(GraphicsKind::Shadows) != GraphicsStep::Low; }
    /// People and land are drawn as finely as if they were this many times as near.
    [[nodiscard]] constexpr float nearness() const { return of(GraphicsKind::Distance, std::array{0.5F, 1.0F, 2.5F, 2.5F}); }
    /// So many people at a time show their pores and wet eyes.
    [[nodiscard]] constexpr std::size_t close_up_people() const { return of(GraphicsKind::Distance, std::array<std::size_t, 4>{0, 2, 8, 8}); }
    /// A screen is drawn with so many times as many pixels along each side as it has.
    [[nodiscard]] constexpr float screen_scale() const { return of(GraphicsKind::Sharpness, std::array{0.7F, 1.0F, 1.25F, 1.5F}); }

    [[nodiscard]] constexpr bool operator==(const GraphicsChoice&) const = default;

private:
    [[nodiscard]] static constexpr GraphicsStep below(GraphicsStep step) {
        return step == GraphicsStep::Low ? step : static_cast<GraphicsStep>(static_cast<std::uint8_t>(step) - 1);
    }

    template <typename T>
    [[nodiscard]] constexpr T of(GraphicsKind kind, const std::array<T, 4>& numbers) const {
        return numbers[static_cast<std::size_t>(step(kind))];
    }

    std::array<GraphicsStep, kGraphicsKinds> steps_{};
};

}  // namespace vw::client
