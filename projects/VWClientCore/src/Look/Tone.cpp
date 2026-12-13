#include <VWClientCore/Look/Tone.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// The curve of sRGB.
float light_of(std::uint32_t part) {
    const auto shown = static_cast<float>(part & 0xFFU) / 255.0F;
    return shown <= 0.04045F ? shown / 12.92F : std::pow((shown + 0.055F) / 1.055F, 2.4F);
}

std::uint32_t part_of(float light) {
    const auto within = std::clamp(light, 0.0F, 1.0F);
    const auto shown = within <= 0.0031308F ? within * 12.92F
                                            : 1.055F * std::pow(within, 1.0F / 2.4F) - 0.055F;
    return static_cast<std::uint32_t>(std::lround(shown * 255.0F));
}

}  // namespace

avatar::Vector3 Tone::to_light(std::uint32_t color) {
    return {light_of(color >> 16U), light_of(color >> 8U), light_of(color)};
}

std::uint32_t Tone::to_color(const avatar::Vector3& light) {
    return part_of(light.x) << 16U | part_of(light.y) << 8U | part_of(light.z);
}

}  // namespace vw::client
