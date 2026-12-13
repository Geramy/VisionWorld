#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Net/TcpConnection.hpp>

#include <vector>

namespace vw::pairing {

/// Between the bytes of cryptography and those of VWShared's sockets.
struct Frames {
    [[nodiscard]] static ByteView for_socket(View message) { return std::as_bytes(message); }
    [[nodiscard]] static Bytes from_socket(ByteView frame) {
        Bytes out;
        out.reserve(frame.size());
        for (const auto byte : frame) {
            out.push_back(std::to_integer<std::uint8_t>(byte));
        }
        return out;
    }

    /// False when the connection is gone.
    [[nodiscard]] static bool send(net::TcpConnection& to, View message) {
        return to.queue(for_socket(message)) && to.flush();
    }

    struct Heard {
        std::vector<Bytes> messages;
        bool is_open;
    };
    /// What was said last may be in it although the other side is gone.
    [[nodiscard]] static Heard hear(net::TcpConnection& from) {
        Heard heard{};
        heard.is_open = from.receive(
            [&](const ByteBuffer& frame) { heard.messages.push_back(from_socket(frame)); });
        return heard;
    }
};

}  // namespace vw::pairing
