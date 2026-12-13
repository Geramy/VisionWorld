#pragma once

#include <VWClientCore/World/Scene.hpp>
#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Weather/CloudWeather.hpp>

#include <cstddef>

namespace vw::client {

/// The sky as this player sees it. It moves by itself, and drifts towards what the
/// server says without anyone noticing.
class SharedSky {
public:
    /// How fast small differences are made up.
    static constexpr double kCatchUpMetresPerSecond = 5.0;
    static constexpr double kCatchUpChangePerSecond = 0.01;
    /// With larger differences the clouds melt away and come back in their place.
    static constexpr double kFarMetres = 300.0;
    static constexpr double kFarChange = 0.5;
    static constexpr double kMeltSeconds = 3.0;

    explicit SharedSky(const CloudWeather& start) : told_(start), shown_(start) {}

    /// Takes in the true weather of this moment.
    void follow(const CloudWeather& told) { told_ = told; }

    void advance(double seconds);
    /// The same, with the true weather where there is news of it. `told` may be null.
    void advance(double seconds, const CloudWeather* told) {
        told_ = told != nullptr ? *told : told_;
        advance(seconds);
    }

    /// What to draw now.
    [[nodiscard]] const CloudWeather& shown() const { return shown_; }
    [[nodiscard]] float cover() const { return shown_.cover * static_cast<float>(strength_); }

    /// Where a scene begins in the pattern of a layer, in metres from 0 to
    /// CloudWeather::kDriftPeriodMetres.
    [[nodiscard]] double pattern_x(std::size_t layer, const Scene::Flat& begins) const;
    [[nodiscard]] double pattern_z(std::size_t layer, const Scene::Flat& begins) const;

private:
    [[nodiscard]] bool is_far_off() const;
    void catch_up(double seconds);

    CloudWeather told_;
    CloudWeather shown_;
    /// 0 when the clouds have melted away.
    double strength_ = 1.0;
};

}  // namespace vw::client
