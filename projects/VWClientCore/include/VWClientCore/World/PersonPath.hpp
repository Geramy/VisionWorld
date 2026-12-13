#pragma once

#include <VWClientCore/World/SceneMove.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {

/// The way one person went, through the places where the server had them. It rounds off
/// corners and uneven steps. Past the newest place it guesses for a moment, then stops.
class PersonPath {
public:
    using Vector3 = avatar::Vector3;

    /// Every place is the average over this long.
    static constexpr double kSmoothSeconds = 0.10;
    /// It guesses at full speed, then ever more slowly.
    static constexpr double kGuessSeconds = 0.15;
    static constexpr double kFadeSeconds = 0.20;

    struct Spot {
        /// Of the server's time.
        double at = 0.0;
        Vector3 place{};
        Vector3 velocity{};
        float yaw = 0.0F;
        float scale = 1.0F;
        /// Grows with each move that the server has from them.
        std::uint32_t sequence = 0;
    };

    enum class News { Nothing, GoesOn, Jumped };

    /// False for a place that is known, and for one from before they were put elsewhere.
    [[nodiscard]] bool is_news(const Spot& spot) const;

    /// Takes in a place, also a late one that fills a gap. Drops what is no news.
    News add(const Spot& spot);

    /// The same way through a scene that begins somewhere else.
    void carry(const SceneMove& move);

    /// Drops what lies so long before `at` that it no longer matters.
    void forget_before(double at);

    [[nodiscard]] bool is_empty() const { return spots_.empty(); }
    [[nodiscard]] double newest() const { return spots_.back().at; }
    /// Whether the newest place is as near to this one.
    [[nodiscard]] bool is_at_end(const Vector3& place, float metres) const;
    /// Seconds between the newest place and the one before. 0 with only one.
    [[nodiscard]] double newest_gap() const;

    /// Not for an empty path.
    [[nodiscard]] Vector3 place_at(double at) const;
    [[nodiscard]] float yaw_at(double at) const;
    [[nodiscard]] float scale_at(double at) const;

private:
    static constexpr std::size_t kMostSpots = 64;

    /// The first place after `at`.
    [[nodiscard]] std::size_t after(double at) const;
    [[nodiscard]] Vector3 sharp_place_at(double at) const;
    [[nodiscard]] Vector3 speed_at_end() const;

    std::vector<Spot> spots_;
    Vector3 speed_at_end_{};
};

}  // namespace vw::client
