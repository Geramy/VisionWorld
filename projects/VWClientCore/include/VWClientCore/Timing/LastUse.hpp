#pragma once

#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <optional>

namespace vw::client {

/// Says when something that was read for somebody may go again. It stays a while after its last use, or
/// whoever walks to and fro would read it again and again.
class LastUse {
public:
    static constexpr std::chrono::minutes kKept{3};

    void use(TimePoint now) { last_ = now; }
    /// False before its first use, too.
    [[nodiscard]] bool is_recent(TimePoint now) const { return last_ && now - *last_ < kKept; }

private:
    std::optional<TimePoint> last_;
};

}  // namespace vw::client
