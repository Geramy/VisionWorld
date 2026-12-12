#pragma once

#include <VWServer/Nature/FineGround.hpp>
#include <VWServer/Nature/LandArea.hpp>
#include <VWServer/Nature/LandPlan.hpp>
#include <VWServer/Nature/StartHill.hpp>

#include <array>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

namespace vw::server {

/// Works out areas on a thread of its own and keeps the ones used last. Any thread may
/// ask it.
class AreaLibrary {
public:
    enum class Need : std::uint8_t {
        /// Someone stands there or wants to go there.
        Now,
        /// Someone may come there, or looks at it on a map.
        Later
    };

    /// One takes 1 to 9 MB, more for more land.
    static constexpr std::size_t kMaxAreas = 24;
    /// Nobody needs more at once, and older wishes of people who went on may be dropped.
    static constexpr std::size_t kMaxWanted = 32;

    explicit AreaLibrary(std::uint64_t seed, std::size_t max_areas = kMaxAreas);
    /// Gives up what it is working on.
    ~AreaLibrary();

    AreaLibrary(const AreaLibrary&) = delete;
    AreaLibrary& operator=(const AreaLibrary&) = delete;

    /// Null while the area is not ready. Asks for it then, and never waits.
    [[nodiscard]] std::shared_ptr<const LandArea> find(const LandAreaId& id, Need need);

    /// Waits until the area is ready.
    [[nodiscard]] std::shared_ptr<const LandArea> get(const LandAreaId& id);

    /// Waits until nobody's question is open.
    void finish();

    [[nodiscard]] const LandPlan& plan() const { return plan_; }
    [[nodiscard]] const StartHill& start_hill() const { return hill_; }

private:
    struct Kept {
        std::shared_ptr<const LandArea> area;
        std::uint64_t last_use = 0;
    };

    void work();
    [[nodiscard]] std::shared_ptr<const LandArea> take_out(const LandAreaId& id);
    void ask_for(const LandAreaId& id, Need need);
    void drop_longest_unused();

    LandPlan plan_;
    StartHill hill_;
    FineGround fine_;
    std::size_t max_areas_;

    std::mutex mutex_;
    std::condition_variable changed_;
    std::map<LandAreaId, Kept> areas_;
    /// By need. Nothing for later is begun while something is needed now.
    std::array<std::deque<LandAreaId>, 2> wanted_;
    std::optional<LandAreaId> making_;
    std::uint64_t use_count_ = 0;
    std::atomic<bool> is_stopping_ = false;
    /// Started by the first question, as many worlds never ask one.
    std::thread thread_;
};

}  // namespace vw::server
