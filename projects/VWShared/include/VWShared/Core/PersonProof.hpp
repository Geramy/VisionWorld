#pragma once

#include <VWShared/Core/PersonKey.hpp>

#include <array>
#include <cstdint>

namespace vw {

/// Says who someone is. Worth nothing until ITransport::vouches_for() it.
struct PersonProof {
    bool operator==(const PersonProof&) const = default;

    PersonKey person;
    std::array<std::uint8_t, 64> signature{};
};

}  // namespace vw
