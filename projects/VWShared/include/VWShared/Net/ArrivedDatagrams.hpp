#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Net/SocketAddress.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>

#ifndef _WIN32
#include <sys/socket.h>
#endif

#include <array>
#include <cstddef>

namespace vw::net {

/// Takes in datagrams, on Linux many with one call.
class ArrivedDatagrams {
public:
    /// How many at most at once.
    static constexpr std::size_t kMost = 32;

    /// Takes in what is there, and returns how many that are. Less than kMost when there are
    /// no more for now.
    std::size_t take(int descriptor);

    /// One byte longer than allowed when it was too long.
    [[nodiscard]] ByteView bytes(std::size_t index) const {
        return ByteView{buffers_[index]}.first(sizes_[index]);
    }
    [[nodiscard]] SocketAddress from(std::size_t index) const;

private:
    std::array<std::array<std::byte, packets::kMaxDatagramBytes + 1>, kMost> buffers_;
    std::array<std::size_t, kMost> sizes_;
    std::array<sockaddr_storage, kMost> addresses_;
    std::array<socklen_t, kMost> address_sizes_;
};

}  // namespace vw::net
