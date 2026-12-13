#pragma once

#include <VWPhysics/Core/Handles.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::physics {

/// Where the thing with a number is kept. One flat array, so that a copy costs little.
class SlotBook {
public:
    static constexpr std::uint32_t kNone = 0xFFFF'FFFF;

    /// kNone when there is no such thing.
    [[nodiscard]] std::uint32_t find(BodyId body) const;
    /// For a number that is not there yet.
    void add(BodyId body, std::uint32_t slot);
    void remove(BodyId body);

private:
    struct Entry {
        BodyId body{};
        std::uint32_t slot = kNone;
    };

    [[nodiscard]] std::size_t home_of(BodyId body) const;
    void insert(const Entry& entry);

    /// A power of two of them, at most half of them taken.
    std::vector<Entry> entries_;
    std::size_t count_ = 0;
};

}  // namespace vw::physics
