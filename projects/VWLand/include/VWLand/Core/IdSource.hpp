#pragma once

#include <algorithm>
#include <cstdint>

namespace vw::land {

/// Gives out ids that no other world server gives out and that are never used
/// again: the server's number, then a count.
class IdSource {
public:
    static constexpr std::uint32_t kCountBits = 48;

    explicit IdSource(std::uint16_t server) : last_(std::uint64_t{server} << kCountBits) {}

    [[nodiscard]] static std::uint16_t server_of(std::uint64_t id) {
        return static_cast<std::uint16_t>(id >> kCountBits);
    }

    template <typename Id>
    [[nodiscard]] Id take() {
        return static_cast<Id>(++last_);
    }

    [[nodiscard]] std::uint64_t last() const { return last_; }

    /// Goes on after the last id of an earlier run of this server.
    void continue_after(std::uint64_t last) { last_ = std::max(last_, last); }

private:
    std::uint64_t last_;
};

}  // namespace vw::land
