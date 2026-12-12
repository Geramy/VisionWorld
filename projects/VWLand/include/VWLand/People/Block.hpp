#pragma once

#include <VWLand/People/BlockKey.hpp>

#include <cstddef>
#include <string>

namespace vw::land {

/// Someone does not want to hear from someone else. Only the one who blocks is ever told.
struct Block {
    using Key = BlockKey;

    /// Of one person.
    static constexpr std::size_t kMaxPerPerson = 200;

    [[nodiscard]] const BlockKey& key() const { return who; }
    [[nodiscard]] bool operator==(const Block&) const = default;

    BlockKey who;
    /// What `by` knew the other as.
    std::string name;
};

}  // namespace vw::land
