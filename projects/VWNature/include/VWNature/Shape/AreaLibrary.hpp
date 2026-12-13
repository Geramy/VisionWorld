#pragma once

#include <VWNature/Land/Need.hpp>
#include <VWNature/Shape/AreaKeeper.hpp>
#include <VWNature/Shape/FineGround.hpp>
#include <VWNature/Shape/LandArea.hpp>
#include <VWNature/Shape/LandPlan.hpp>
#include <VWNature/Shape/StartHill.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>

namespace vw::nature {

/// The areas of one land. See AreaKeeper.
class AreaLibrary {
public:
    /// One takes 1 to 9 MB, more for more land.
    static constexpr std::size_t kMaxAreas = 24;

    explicit AreaLibrary(std::uint64_t seed, std::size_t max_areas = kMaxAreas);

    /// Null while the area is not ready. Asks for it then, and never waits.
    [[nodiscard]] std::shared_ptr<const LandArea> find(const LandAreaId& id, Need need) {
        return keeper_.find(id, need);
    }

    /// Waits until the area is ready.
    [[nodiscard]] std::shared_ptr<const LandArea> get(const LandAreaId& id) { return keeper_.get(id); }

    /// Waits until nobody's question is open.
    void finish() { keeper_.finish(); }

    [[nodiscard]] const LandPlan& plan() const { return plan_; }
    [[nodiscard]] const StartHill& start_hill() const { return hill_; }

private:
    LandPlan plan_;
    StartHill hill_;
    FineGround fine_;
    /// Last, as its thread uses all of the above.
    AreaKeeper<LandAreaId, LandArea> keeper_;
};

}  // namespace vw::nature
