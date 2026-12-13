#pragma once

#include <VWShared/Net/DatagramBatch.hpp>
#include <VWShared/Net/SendingThread.hpp>

#include <cstddef>
#include <functional>
#include <memory>

namespace vw::net {

/// The datagrams of one step of the world. Few leave at once with flush(), and many beside
/// the next work in a thread of their own.
class Outbox {
public:
    /// Fewer than this leave sooner without another thread.
    static constexpr std::size_t kWorthAThread = 32;

    /// `send` empties a batch, in whichever thread.
    explicit Outbox(std::function<void(DatagramBatch&)> send) : send_(std::move(send)) {}

    void add(const SocketAddress& to, ByteView head, ByteView body) { batch_.add(to, head, body); }
    void flush();
    /// Returns once all that was flushed has left.
    void finish() { thread_.reset(); }

private:
    std::function<void(DatagramBatch&)> send_;
    DatagramBatch batch_;
    /// Only where so many were sent.
    std::unique_ptr<SendingThread> thread_;
};

}  // namespace vw::net
