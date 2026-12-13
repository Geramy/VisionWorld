#pragma once

#include <VWShared/Chat/Seal.hpp>
#include <VWShared/Core/Bytes.hpp>

#include <cstdint>

namespace vw::server {

/// SipHash-2-4 with 128 bits. Without the key nobody can make or foresee one.
struct KeyedHash {
    struct Key {
        [[nodiscard]] static Key random();

        std::uint64_t low = 0;
        std::uint64_t high = 0;
    };

    [[nodiscard]] static chat::Seal of(ByteView bytes, const Key& key);
};

}  // namespace vw::server
