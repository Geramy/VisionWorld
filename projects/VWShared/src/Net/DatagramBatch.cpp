#include <VWShared/Net/DatagramBatch.hpp>

#ifndef _WIN32
#include <sys/socket.h>
#include <sys/uio.h>
#endif

#ifdef __linux__
#include <netinet/in.h>
#include <netinet/udp.h>
#endif

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <string_view>

namespace vw::net {
namespace {

std::string_view bytes_of(const SocketAddress& address) {
    return {reinterpret_cast<const char*>(address.data()), static_cast<std::size_t>(address.size())};
}

}  // namespace

#ifdef __linux__

struct DatagramBatch::Calls {
    /// The size of the parts, in the form that the system wants.
    struct alignas(cmsghdr) Control {
        std::array<std::byte, CMSG_SPACE(sizeof(std::uint16_t))> bytes{};
    };

    std::vector<iovec> parts;
    std::vector<mmsghdr> messages;
    std::vector<Control> controls;
    /// The first datagram of each message, by its place in the order.
    std::vector<std::size_t> firsts;
    /// Until a system says that it cannot cut one large message into datagrams.
    bool can_cut = true;
};

void DatagramBatch::send(int descriptor) {
    /// The system takes no more datagrams, and no more bytes, in one message.
    constexpr std::size_t kMostParts = 64;
    constexpr std::size_t kMostBytes = 60'000;

    sort();
    auto& [parts, messages, controls, firsts, can_cut] = *calls_;
    parts.clear();
    messages.clear();
    firsts.clear();
    // The addresses of these are kept, so they must not move any more.
    parts.resize(order_.size());
    controls.resize(std::max(controls.size(), order_.size()));
    for (std::size_t first = 0; first < order_.size();) {
        const auto& front = datagrams_[order_[first].index];
        std::size_t bytes = 0;
        auto end = first;
        for (; end < order_.size() && end - first < kMostParts; ++end) {
            const auto& next = datagrams_[order_[end].index];
            // All parts but the last must have the same size.
            if (end > first && (!can_cut || next.size > front.size || bytes + next.size > kMostBytes ||
                                datagrams_[order_[end - 1].index].size != front.size ||
                                bytes_of(next.to) != bytes_of(front.to))) {
                break;
            }
            parts[end] = {bytes_.data() + next.from, next.size};
            bytes += next.size;
        }
        mmsghdr message{};
        // Only read, whatever the type says.
        message.msg_hdr.msg_name = const_cast<sockaddr*>(front.to.data());
        message.msg_hdr.msg_namelen = front.to.size();
        message.msg_hdr.msg_iov = &parts[first];
        message.msg_hdr.msg_iovlen = end - first;
        if (end - first > 1) {
            auto& control = controls[messages.size()];
            message.msg_hdr.msg_control = control.bytes.data();
            message.msg_hdr.msg_controllen = control.bytes.size();
            auto* header = CMSG_FIRSTHDR(&message.msg_hdr);
            header->cmsg_level = IPPROTO_UDP;
            header->cmsg_type = UDP_SEGMENT;
            header->cmsg_len = CMSG_LEN(sizeof(std::uint16_t));
            const auto size = static_cast<std::uint16_t>(front.size);
            std::memcpy(CMSG_DATA(header), &size, sizeof(size));
        }
        messages.push_back(message);
        firsts.push_back(first);
        first = end;
    }
    for (std::size_t sent = 0; sent < messages.size();) {
        const auto count = ::sendmmsg(descriptor, &messages[sent],
                                      static_cast<unsigned>(std::min<std::size_t>(messages.size() - sent, 1024)), 0);
        if (count > 0) {
            sent += static_cast<std::size_t>(count);
            continue;
        }
        if (errno == EINTR) {
            continue;
        }
        // The first one could not leave. Alone its datagrams may.
        const auto parts_of_it = messages[sent].msg_hdr.msg_iovlen;
        if (parts_of_it > 1 && errno != EAGAIN && errno != EWOULDBLOCK) {
            const auto is_about_cutting = errno == EINVAL || errno == EIO || errno == EOPNOTSUPP;
            auto has_left = false;
            for (std::size_t i = 0; i < parts_of_it; ++i) {
                has_left |= send_one(descriptor, datagrams_[order_[firsts[sent] + i].index]);
            }
            // Otherwise the address is to blame.
            can_cut = can_cut && !(is_about_cutting && has_left);
        }
        ++sent;
    }
    clear();
}

#else

struct DatagramBatch::Calls {};

void DatagramBatch::send(int descriptor) {
    for (const auto& datagram : datagrams_) {
        send_one(descriptor, datagram);
    }
    clear();
}

#endif

DatagramBatch::DatagramBatch() : calls_(std::make_unique<Calls>()) {}
DatagramBatch::~DatagramBatch() = default;
DatagramBatch::DatagramBatch(DatagramBatch&&) noexcept = default;
DatagramBatch& DatagramBatch::operator=(DatagramBatch&&) noexcept = default;

void DatagramBatch::add(const SocketAddress& to, ByteView head, ByteView body) {
    datagrams_.push_back({to, bytes_.size(), head.size() + body.size()});
    bytes_.insert(bytes_.end(), head.begin(), head.end());
    bytes_.insert(bytes_.end(), body.begin(), body.end());
}

void DatagramBatch::append(const DatagramBatch& other) {
    for (const auto& datagram : other.datagrams_) {
        datagrams_.push_back({datagram.to, bytes_.size() + datagram.from, datagram.size});
    }
    bytes_.insert(bytes_.end(), other.bytes_.begin(), other.bytes_.end());
}

void DatagramBatch::clear() {
    datagrams_.clear();
    bytes_.clear();
}

void DatagramBatch::sort() {
    order_.clear();
    order_.reserve(datagrams_.size());
    for (std::uint32_t index = 0; index < datagrams_.size(); ++index) {
        order_.push_back({std::hash<std::string_view>{}(bytes_of(datagrams_[index].to)), index});
    }
    std::ranges::sort(order_);
}

bool DatagramBatch::send_one(int descriptor, const Datagram& datagram) const {
#ifdef _WIN32
    while (::sendto(static_cast<SOCKET>(descriptor),
                    reinterpret_cast<const char*>(bytes_.data() + datagram.from),
                    static_cast<int>(datagram.size), 0, datagram.to.data(),
                    datagram.to.size()) < 0) {
        if (WSAGetLastError() != WSAEINTR) {
            return false;
        }
    }
    return true;
#else
    while (::sendto(descriptor, bytes_.data() + datagram.from, datagram.size, 0, datagram.to.data(),
                    datagram.to.size()) < 0) {
        if (errno != EINTR) {
            return false;
        }
    }
    return true;
#endif
}

}  // namespace vw::net
