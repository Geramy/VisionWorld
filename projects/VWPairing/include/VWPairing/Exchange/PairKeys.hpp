#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>

namespace vw::pairing {

/// What a pair keeps. The key that both agreed on is in neither of them.
struct PairKeys {
    /// For the handshake of every connection.
    Bytes32 session;
    /// For recognising each other in an announcement.
    Bytes32 hint;
    /// Names the pair, and tells nobody anything.
    Bytes32 name;

    [[nodiscard]] bool operator==(const PairKeys&) const = default;
};

}  // namespace vw::pairing
