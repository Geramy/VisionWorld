#pragma once

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

namespace vw {

/// The ways over the ground from one position to many. Costs less than offset_between for each
/// and gives the same numbers.
class WaysFrom {
public:
    explicit WaysFrom(const wire::WorldPosition& from)
        : start_(place_of(from)), frame_(globe::LocalFrame::facing_north(start_)), height_(start_.height()),
          from_centre_(start_.from_centre().length()) {}

    [[nodiscard]] wire::Vec3 to(const wire::WorldPosition& goal) const;

private:
    globe::Place start_;
    globe::LocalFrame frame_;
    double height_;
    double from_centre_;
};

}  // namespace vw
