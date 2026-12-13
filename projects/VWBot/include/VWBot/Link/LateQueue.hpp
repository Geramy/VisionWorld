#pragma once

#include <VWShared/Core/TickClock.hpp>

#include <map>
#include <optional>
#include <utility>

namespace vw::bot {

/// Holds things until they arrive, in the order in which they do.
template <typename Thing>
class LateQueue {
public:
    /// Without a time it is lost.
    void hold(std::optional<TimePoint> arrives_at, Thing thing) {
        if (arrives_at) {
            waiting_.emplace(*arrives_at, std::move(thing));
        }
    }

    /// The next thing that has arrived by `now`, if any.
    [[nodiscard]] std::optional<Thing> take(TimePoint now) {
        if (waiting_.empty() || waiting_.begin()->first > now) {
            return std::nullopt;
        }
        return std::move(waiting_.extract(waiting_.begin()).mapped());
    }

private:
    std::multimap<TimePoint, Thing> waiting_;
};

}  // namespace vw::bot
