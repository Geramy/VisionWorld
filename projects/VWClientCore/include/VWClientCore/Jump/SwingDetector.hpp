#pragma once

#include <VWClientCore/Jump/HeightTrack.hpp>

#include <optional>

namespace vw::client {

/// Notices when both hands swing up quickly together, as they do in a jump. For
/// people who sit or do not want to hop.
class SwingDetector {
public:
    /// Takes the heights of the hands above the neck, empty for a hand that cannot be
    /// seen. `is_busy` while a hand pinches. True once for each swing.
    bool watch(double seconds, const std::optional<float>& left, const std::optional<float>& right,
               bool is_busy);

private:
    HeightTrack left_;
    HeightTrack right_;
    bool is_ready_ = true;
};

}  // namespace vw::client
