#pragma once

#include <VWScanCore/Size/PicturePair.hpp>

#include <optional>
#include <span>

namespace vw::scan {

/// Which way is up in a model made from pictures, with length 1. People keep their head
/// level, so the line between the two lenses lies flat, whichever way they look. Nothing when
/// all pictures were taken from nearly the same direction.
[[nodiscard]] std::optional<avatar::Vector3> find_up(std::span<const PicturePair> pairs);

}  // namespace vw::scan
