#pragma once

#include <VWShared/Core/Sha256.hpp>

#include <algorithm>

namespace vw::packets {

/// The name of the file that one of the structs in Files.fbs is about.
template <typename Struct>
[[nodiscard]] Sha256::Digest hash_of(const Struct& about) {
    Sha256::Digest hash{};
    std::ranges::copy(*about.hash(), hash.begin());
    return hash;
}

}  // namespace vw::packets
