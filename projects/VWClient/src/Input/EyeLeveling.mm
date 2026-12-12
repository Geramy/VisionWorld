#include <VWClient/Input/EyeLeveling.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Jump/NeckHeight.hpp>

#include <format>

namespace vw::client {

void EyeLeveling::follow(const std::optional<float>& neck, bool is_moving, float seconds) {
    if (!neck) {
        return;
    }
    level_.follow(NeckHeight::eyes_over(*neck), is_moving, seconds);
    if (const auto eyes = level_.take_measured()) {
        StartupLog::write(std::format("The player's eyes are at {:.2f} m and the avatar's at {:.2f} m",
                                      *eyes, level_.avatars_eyes()));
    }
}

}  // namespace vw::client
