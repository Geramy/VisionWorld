#pragma once

#include <VWShared/Core/Ids.hpp>

#include <chrono>

namespace vw::net {

/// A player whom the server lets a device exchange packets with; see ITransport::introduce.
/// The two devices learn each other's key and address on the internet.
struct Acquaintance {
    /// What the server said holds for so long, unless it says something else.
    static constexpr std::chrono::minutes kLasts{5};

    bool operator==(const Acquaintance&) const = default;

    PlayerId player{};
    /// Their connection to the server.
    PeerId peer{};
};

}  // namespace vw::net
