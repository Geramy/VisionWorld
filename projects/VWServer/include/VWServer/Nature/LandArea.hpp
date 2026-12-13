#pragma once

#include <VWServer/Nature/FineGround.hpp>
#include <VWServer/Nature/LandPlan.hpp>
#include <VWServer/Nature/Rivers.hpp>
#include <VWServer/Nature/SmoothGround.hpp>
#include <VWServer/Nature/StartHill.hpp>

#include <atomic>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace vw::server {

/// The finished ground of one area, for any place in it. Making it takes a second or
/// so, asking it less than a microsecond. All places are metres from the start.
class LandArea {
public:
    /// Null when `should_stop` became true meanwhile.
    [[nodiscard]] static std::shared_ptr<const LandArea> make(const LandPlan& plan,
                                                              const StartHill& hill,
                                                              const FineGround& fine,
                                                              const LandAreaId& id,
                                                              const std::atomic<bool>& should_stop);

    /// Metres above the sea.
    [[nodiscard]] double height(double x, double z, FineGround::Memory& memory) const;

    /// The surface of a river or lake in metres above the sea; see Rivers::level_at.
    [[nodiscard]] std::optional<double> water(double x, double z, double beyond, double narrowest,
                                              FineGround::Memory& memory) const;

    [[nodiscard]] const Rivers& rivers() const { return rivers_; }
    [[nodiscard]] std::size_t bytes() const { return ground_.bytes() + rivers_.bytes(); }

private:
    LandArea(const LandPlan& plan, const StartHill& hill, const FineGround& fine,
             const Relief& relief, const Drainage& drainage);

    void read_climate(const LandPlan& plan, const Relief& relief);
    [[nodiscard]] double desert(double x, double z) const;

    StartHill hill_;
    FineGround fine_;
    SmoothGround ground_;
    Rivers rivers_;
    /// From 0 to 1 for every square kilometre, from the corner of the area.
    Grid<float> deserts_;
    double corner_x_;
    double corner_z_;
};

}  // namespace vw::server
