#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Net/SocketAddress.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace vw::net {

/// Datagrams that leave together. A server has some for each of its players in each step, and
/// asking the system for each alone takes longer than finding out what to say. Linux takes all
/// for one address at once, and many addresses with one call. On the wire they look the same.
class DatagramBatch {
public:
    DatagramBatch();
    ~DatagramBatch();
    DatagramBatch(DatagramBatch&&) noexcept;
    DatagramBatch& operator=(DatagramBatch&&) noexcept;

    /// `head` and then `body` make one datagram.
    void add(const SocketAddress& to, ByteView head, ByteView body);
    /// All of the other after its own.
    void append(const DatagramBatch& other);
    [[nodiscard]] std::size_t size() const { return datagrams_.size(); }
    void clear();

    /// Calls `visit(const SocketAddress& to, ByteView datagram)` for each, in their order.
    template <typename Visit>
    void for_each(Visit&& visit) const {
        for (const auto& datagram : datagrams_) {
            visit(datagram.to, ByteView{bytes_}.subspan(datagram.from, datagram.size));
        }
    }

    /// Sends all through the socket and is empty then. Those for one address leave in the
    /// order in which they came. Whatever the system has no room for is lost.
    void send(int descriptor);

private:
    struct Datagram {
        SocketAddress to;
        std::size_t from;
        std::size_t size;
    };
    struct Order {
        std::uint64_t key;
        std::uint32_t index;
        auto operator<=>(const Order&) const = default;
    };
    /// What the system wants to read.
    struct Calls;

    void sort();
    /// False when the system did not take it.
    bool send_one(int descriptor, const Datagram& datagram) const;

    /// All datagrams in a row. Keeps its room, like the others.
    ByteBuffer bytes_;
    std::vector<Datagram> datagrams_;
    std::vector<Order> order_;
    std::unique_ptr<Calls> calls_;
};

}  // namespace vw::net
