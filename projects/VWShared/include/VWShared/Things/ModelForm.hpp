#pragma once

#include <VWShared/Core/Sha256.hpp>
#include <VWShared/Things/ThingSize.hpp>

#include <cstdint>

namespace vw::things {

/// What somebody imported: the file that holds its shape, and what everyone has to know of it
/// before that has arrived.
struct ModelForm {
    /// See ImportLimits.
    [[nodiscard]] bool is_valid() const;

    /// The size that it has when its longest side is so long, in millimetres. It is never
    /// stretched, but nothing gets thinner than a thing may be.
    [[nodiscard]] ThingSize scaled_to(std::int32_t longest) const;
    [[nodiscard]] std::int32_t longest_made() const;

    [[nodiscard]] bool operator==(const ModelForm&) const = default;

    Sha256::Digest file{};
    /// The length of that file.
    std::uint32_t bytes = 0;
    /// Of the finest picture of it.
    std::uint32_t triangles = 0;
    /// As its maker made it, in millimetres.
    ThingSize made{};
};

}  // namespace vw::things
