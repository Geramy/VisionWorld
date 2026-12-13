#pragma once

#include <VWShared/Net/FrameReader.hpp>
#include <VWShared/Net/Socket.hpp>

#include <array>
#include <chrono>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>

namespace vw::net {

/// Carries frames over one TCP connection.
class TcpConnection {
public:
    /// A peer that lets more than this wait for it does not read.
    static constexpr std::size_t kMaxUnsentBytes = std::size_t{256} * 1024;

    /// One call to receive() takes in about this much, so that a busy peer cannot
    /// hold up the others.
    static constexpr std::size_t kMaxReceivedAtOnce = std::size_t{64} * 1024;

    /// Nothing when the server does not answer in time.
    [[nodiscard]] static std::optional<TcpConnection> open(const SocketAddress& server,
                                                           std::chrono::milliseconds timeout);

    explicit TcpConnection(Socket socket);

    /// For a peer who has not shown yet who they are.
    void allow_frames_of(std::size_t longest) { reader_.allow(longest); }

    /// Queues a frame. False when too much is waiting already.
    [[nodiscard]] bool queue(ByteView frame);

    /// Sends as much of the queue as the system takes. False when the
    /// connection is gone.
    [[nodiscard]] bool flush();

    [[nodiscard]] std::size_t unsent_bytes() const { return unsent_.size(); }

    /// Calls `handler(ByteBuffer frame)` for each frame that has arrived. False
    /// when the peer closed the connection or broke the rules.
    template <typename Handler>
    [[nodiscard]] bool receive(Handler&& handler) {
        std::array<std::byte, 16 * 1024> buffer;
        for (std::size_t received = 0; received < kMaxReceivedAtOnce;) {
            const auto size = receive_some(buffer);
            if (!size) {
                return false;
            }
            if (*size == 0) {
                break;
            }
            received += *size;
            reader_.push(ByteView{buffer}.first(*size));
            while (auto frame = reader_.next()) {
                handler(std::move(*frame));
            }
            if (reader_.is_broken()) {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] const Socket& socket() const { return socket_; }

    /// Waits until something arrives. May return early.
    void wait(std::chrono::milliseconds timeout) const;

private:
    /// How much arrived: 0 when there is nothing yet, nullopt when the
    /// connection is gone.
    [[nodiscard]] std::optional<std::size_t> receive_some(std::span<std::byte> buffer);

    Socket socket_;
    FrameReader reader_;
    ByteBuffer unsent_;
};

}  // namespace vw::net
