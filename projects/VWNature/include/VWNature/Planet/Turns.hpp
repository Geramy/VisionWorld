#pragma once

/// Angles in whole turns, from 0 to 1. The sine and the arc tangent of the standard library
/// differ between systems in their last digits, these do not.
namespace vw::nature::turns {

/// For `turn` from 0 to 1.
[[nodiscard]] double sine(double turn);
[[nodiscard]] double cosine(double turn);

/// How far (along, up) is turned away from (1, 0) towards (0, 1): from 0 to below 1. Any
/// length will do; it is 0 if both are 0.
[[nodiscard]] double of(double up, double along);

}  // namespace vw::nature::turns
