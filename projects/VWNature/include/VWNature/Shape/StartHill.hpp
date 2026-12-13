#pragma once

#include <VWNature/Land/LandNoise.hpp>

#include <cstdint>

namespace vw::nature {

/// The flat and dry hill that everyone starts on. All places are metres from the start.
class StartHill {
public:
    /// Up to here the hill is all there is.
    static constexpr double kRadius = 60.0;
    /// From here on it is gone.
    static constexpr double kEnd = 170.0;

    explicit StartHill(std::uint64_t seed) : noise_(seed) {}

    /// Metres above the start.
    [[nodiscard]] double height(double x, double z) const;

    /// True where nothing but the hill counts, also one metre around.
    [[nodiscard]] static bool is_all(double x, double z) {
        return x * x + z * z < (kRadius - 2.0) * (kRadius - 2.0);
    }

    /// 1 on the hill and 0 beyond it.
    [[nodiscard]] static double share(double x, double z);

private:
    LandNoise noise_;
};

}  // namespace vw::nature
