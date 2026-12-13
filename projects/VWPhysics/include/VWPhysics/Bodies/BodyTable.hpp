#pragma once

#include <VWPhysics/Bodies/Body.hpp>
#include <VWPhysics/Bodies/BodyView.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::physics {

/// All things, one flat array for each use. A thing keeps its slot until it is removed.
class BodyTable {
public:
    static constexpr std::uint32_t kNone = SlotBook::kNone;

    /// The new slot. The number must not be there yet.
    [[nodiscard]] std::uint32_t add(const Body& body, const Stand& stand, const Flight& flight);
    void remove(std::uint32_t slot);
    [[nodiscard]] std::uint32_t find(BodyId body) const { return book_.find(body); }
    [[nodiscard]] std::size_t count() const { return bodies.size() - free_.size(); }
    /// Including those that are free.
    [[nodiscard]] std::uint32_t slots() const { return static_cast<std::uint32_t>(bodies.size()); }
    [[nodiscard]] bool is_taken(std::uint32_t slot) const { return bodies[slot].leaf != kNone; }

    [[nodiscard]] BodyView view(std::uint32_t slot) const;
    [[nodiscard]] BodyId id(std::uint32_t slot) const { return bodies[slot].card.body; }

    std::vector<Body> bodies;
    std::vector<Stand> stands;
    std::vector<Flight> flights;
    std::vector<Gain> gains;

private:
    SlotBook book_;
    std::vector<std::uint32_t> free_;
};

}  // namespace vw::physics
