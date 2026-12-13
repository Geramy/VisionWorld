#include <VWClient/Weather/CloudView.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {

static_assert(CloudWeather::kDriftPeriodMetres == static_cast<double>(VWCloudPeriodMetres) &&
              CloudWeather::kChangePeriod == static_cast<double>(VWCloudChangePeriod));

CloudWeather CloudView::weather_now() {
    const auto chosen = [NSUserDefaults.standardUserDefaults doubleForKey:@"CloudTime"];
    return CloudWeather::standard_at(chosen > 0.0 ? chosen : NSDate.date.timeIntervalSince1970);
}

VWClouds CloudView::of(const SharedSky& sky, const Scene& scene) {
    VWClouds clouds{};
    for (std::size_t i = 0; i < CloudWeather::kLayers; ++i) {
        clouds.pattern[i] = {static_cast<float>(sky.pattern_x(i, scene.origin())),
                             static_cast<float>(sky.pattern_z(i, scene.origin()))};
    }
    clouds.change = static_cast<float>(sky.shown().change);
    clouds.cover = sky.cover();
    clouds.seed = sky.shown().seed;
    return clouds;
}

}  // namespace vw::client
