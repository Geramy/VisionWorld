#pragma once

#include <VWNature/Shape/Relief.hpp>

namespace vw::nature {

/// Wears land down by running water while it rises from below. The more water comes
/// through a place and the steeper it is, the faster it sinks, which carves valleys
/// that join and leaves ridges between them.
class WaterWear {
public:
    /// `time` is how long each step takes. With 1 the ground rises by Relief::rise.
    static void wear(Relief& relief, int steps, float time);

private:
    static void one_step(Relief& relief, float time);
};

}  // namespace vw::nature
