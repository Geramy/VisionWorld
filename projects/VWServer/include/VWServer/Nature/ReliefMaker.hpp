#pragma once

#include <VWServer/Nature/Grid.hpp>
#include <VWServer/Nature/LandPlan.hpp>
#include <VWServer/Nature/Relief.hpp>
#include <VWServer/Nature/StartHill.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw::server {

/// Turns the plan of one area into ground that water has worn, coarse at first and then
/// finer and finer, as the large valleys take the longest.
class ReliefMaker {
public:
    static constexpr double kCoarsestMetres = 128.0;
    static constexpr double kFinestMetres = 32.0;

    ReliefMaker(const LandPlan& plan, const StartHill& hill, const LandAreaId& id);

    /// Empty when `should_stop` became true meanwhile.
    [[nodiscard]] std::optional<Relief> make(const std::atomic<bool>& should_stop);

private:
    /// What the plan says at each coarsest cell, as asking it is slow. Land of
    /// other areas is left out.
    void read_plan();
    void lay_out(Relief& relief) const;
    [[nodiscard]] double lie_at(double x, double z, const Relief& relief) const;
    [[nodiscard]] float start_height(double x, double z) const;
    [[nodiscard]] static double worn_before(const Relief& coarse, double x, double z);

    const LandPlan& plan_;
    const StartHill& hill_;
    LandAreaId id_;
    /// All areas share the corners of their cells, so that they agree on the sea between.
    double corner_x_ = 0.0;
    double corner_z_ = 0.0;
    std::size_t side_ = 0;
    Grid<double> lie_;
    Grid<double> rise_;
    Grid<double> softness_;
    Grid<double> rain_;
};

}  // namespace vw::server
