#pragma once

#include <VWServer/Nature/Drainage.hpp>
#include <VWServer/Nature/Relief.hpp>
#include <VWServer/Nature/Rivers.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::server {

/// Widens rivers into lakes where the land around them is flat.
class Lakes {
public:
    Lakes(const Relief& relief, const Drainage& drainage) : relief_(relief), drainage_(drainage) {}

    /// Adds round stretches of still water to the rivers, and brings the rivers inside to
    /// the same level. They still never run uphill.
    void join(std::vector<Rivers::Reach>& rivers) const;

private:
    struct Circle {
        float x = 0.0F;
        float z = 0.0F;
        float radius = 0.0F;
    };
    /// Circles that overlap, so that no lake is quite round.
    struct Lake {
        std::vector<Circle> circles;
        float level = 0.0F;

        [[nodiscard]] bool covers(float x, float z) const;
    };

    /// The largest lake that fits at a cell. Empty when the land is too steep.
    [[nodiscard]] std::optional<Lake> fit(std::uint32_t cell) const;
    [[nodiscard]] bool is_flat(const Circle& circle, float level) const;
    /// False, and changes nothing, when a river would have to climb into the lake.
    static bool level_rivers(const Lake& lake, std::vector<Rivers::Reach>& rivers);

    const Relief& relief_;
    const Drainage& drainage_;
};

}  // namespace vw::server
