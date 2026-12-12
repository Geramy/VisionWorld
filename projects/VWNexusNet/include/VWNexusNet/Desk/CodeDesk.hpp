#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <LemonadeNexus/Network/RateLimiter.hpp>

#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <string>

namespace vw::nexus {

/// Decides who gets a code. Anyone may ask, so it only keeps one address, and all
/// of them together, from asking too often.
class CodeDesk {
public:
    /// An invite, or nothing when the network gives none.
    using Issue = std::function<std::optional<std::string>()>;

    struct Limits {
        std::uint32_t per_address_per_minute = 10;
        /// Nexus keeps at most 64 unused codes of one owner.
        std::uint32_t per_minute = 60;
    };

    struct Answer {
        /// An HTTP status.
        int status;
        ByteBuffer body;
    };

    CodeDesk(Issue issue, const Limits& limits);

    /// `from` is a Neighbourhood. For any thread.
    [[nodiscard]] Answer ask(const std::string& from);

private:
    Issue issue_;
    ::nexus::network::RateLimiter per_address_;
    ::nexus::network::RateLimiter together_;
    /// One code at a time is made.
    std::mutex issuing_;
};

}  // namespace vw::nexus
