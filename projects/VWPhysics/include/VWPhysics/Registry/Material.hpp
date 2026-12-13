#pragma once

namespace vw::physics {

/// What a thing is made of.
struct Material {
    /// 0 slips on everything, 1 holds on a slope of 45 degrees.
    float friction = 0.6F;
    /// How much of its speed it keeps when it bounces, from 0 to 1.
    float bounce = 0.0F;
    /// Kilograms per cubic metre. Water has 1000.
    float density = 600.0F;
    /// What rolling costs, as a part of the weight: 0.01 on a road, 0.1 on grass.
    float rolling = 0.02F;
};

}  // namespace vw::physics
