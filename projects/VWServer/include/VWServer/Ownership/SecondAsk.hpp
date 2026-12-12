#pragma once

#include <VWLand/Areas/LandArea.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <optional>

namespace vw::server {

/// Has a player ask twice before they lose land for good.
class SecondAsk {
public:
    /// A second tap that was not meant comes sooner than this.
    static constexpr std::chrono::milliseconds kSoonest{1'000};
    static constexpr std::chrono::seconds kLatest{30};

    /// Whether they asked the same before, about land that is still as it was.
    [[nodiscard]] bool confirms(const land::LandArea& area, TimePoint now) {
        if (!first_ || first_->area != area || now - first_->at > kLatest) {
            first_ = First{area, now};
            return false;
        }
        if (now - first_->at < kSoonest) {
            return false;
        }
        first_.reset();
        return true;
    }

private:
    struct First {
        land::LandArea area;
        TimePoint at;
    };

    std::optional<First> first_;
};

}  // namespace vw::server
