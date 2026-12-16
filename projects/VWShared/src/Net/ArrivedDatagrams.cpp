#include <VWShared/Net/ArrivedDatagrams.hpp>

#ifndef _WIN32
#include <sys/uio.h>
#endif

#include <algorithm>
#include <cerrno>
#include <cstring>

namespace vw::net {

#ifdef __linux__

std::size_t ArrivedDatagrams::take(int descriptor) {
    std::array<iovec, kMost> parts;
    std::array<mmsghdr, kMost> messages{};
    for (std::size_t i = 0; i < kMost; ++i) {
        parts[i] = {buffers_[i].data(), buffers_[i].size()};
        messages[i].msg_hdr.msg_name = &addresses_[i];
        messages[i].msg_hdr.msg_namelen = sizeof(addresses_[i]);
        messages[i].msg_hdr.msg_iov = &parts[i];
        messages[i].msg_hdr.msg_iovlen = 1;
    }
    while (true) {
        const auto count = ::recvmmsg(descriptor, messages.data(), kMost, MSG_DONTWAIT, nullptr);
        if (count >= 0) {
            for (std::size_t i = 0; i < static_cast<std::size_t>(count); ++i) {
                sizes_[i] = messages[i].msg_len;
                address_sizes_[i] = messages[i].msg_hdr.msg_namelen;
            }
            return static_cast<std::size_t>(count);
        }
        if (errno != EINTR) {
            return 0;
        }
    }
}

#else

std::size_t ArrivedDatagrams::take(int descriptor) {
    std::size_t count = 0;
    while (count < kMost) {
        address_sizes_[count] = sizeof(addresses_[count]);
#ifdef _WIN32
        const auto size = ::recvfrom(static_cast<SOCKET>(descriptor),
                                     reinterpret_cast<char*>(buffers_[count].data()),
                                     static_cast<int>(buffers_[count].size()), 0,
                                     reinterpret_cast<sockaddr*>(&addresses_[count]), &address_sizes_[count]);
        if (size >= 0) {
            sizes_[count++] = static_cast<std::size_t>(size);
        } else if (WSAGetLastError() != WSAEINTR) {
            break;
        }
#else
        const auto size = ::recvfrom(descriptor, buffers_[count].data(), buffers_[count].size(), MSG_DONTWAIT,
                                     reinterpret_cast<sockaddr*>(&addresses_[count]), &address_sizes_[count]);
        if (size >= 0) {
            sizes_[count++] = static_cast<std::size_t>(size);
        } else if (errno != EINTR) {
            break;
        }
#endif
    }
    return count;
}

#endif

SocketAddress ArrivedDatagrams::from(std::size_t index) const {
    return SocketAddress::filled_by([&](sockaddr* address, socklen_t* size) {
        std::memcpy(address, &addresses_[index], std::min<std::size_t>(address_sizes_[index], *size));
        *size = address_sizes_[index];
    });
}

}  // namespace vw::net
