#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClientCore/Jump/JumpControls.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>
#include <VWClientCore/World/PlayerStance.hpp>

#include <cstdio>
#include <memory>

namespace vw::client {

/// Writes one line for each frame to motion.csv in the app's Documents folder, to
/// find out what moves unevenly. Launch with "-LogMotion YES".
class MotionLog {
public:
    /// `hands` must outlive the log.
    explicit MotionLog(HandReader& hands);

    /// `shown_at` is when the frame reaches the player's eyes, `seconds` after the
    /// one before.
    void write(double shown_at, float seconds, const PlayerStance& head, const BodyHeights& body,
               const WalkInput& input, const RoomPlacement& room, float view_height);

private:
    struct Close {
        void operator()(std::FILE* file) const { std::fclose(file); }
    };

    HandReader& hands_;
    std::unique_ptr<std::FILE, Close> file_;
};

}  // namespace vw::client
