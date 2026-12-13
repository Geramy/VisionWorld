#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Packets/Land/VWCityPacket.hpp>

#include <chrono>
#include <cstdint>
#include <map>
#include <optional>
#include <unordered_map>

namespace vw::server {

/// What everyone near a city may know about it. Each plan is made once, however many
/// look at it, and again after a change but not more often than once a second.
class CityPlans {
public:
    /// The edition of the last plan that someone got of each city near them.
    using Told = std::map<land::CityPlace, std::uint64_t>;

    explicit CityPlans(const land::LandBooks& books);

    /// Something happened. `books` already knows about it.
    void note(const land::LandChanges& changes, const land::LandBooks& books);
    /// Another server changed things, and nobody knows which.
    void start_over(const land::LandBooks& books);

    /// The plan to send next to someone at `place`, or null when they know all. Takes it
    /// as told. Of a city that is no more they hear that its land is free.
    [[nodiscard]] const packets::VWCityPacket* next_for(Told& told,
                                                        const wire::WorldPosition& place,
                                                        const land::LandBooks& books,
                                                        TimePoint now);

    [[nodiscard]] static land::CityPlan plan_of(const land::CityPlace& place,
                                                const land::LandBooks& books);

private:
    static constexpr std::chrono::seconds kTimeBetweenEditions{1};
    /// Plans that nobody looked at for this long are thrown away.
    static constexpr std::chrono::seconds kTimeToKeep{60};
    /// Whoever walks to and fro over the limit does not hear the same again and again.
    static constexpr double kMarginMetres = 200.0;

    struct Sheet {
        packets::VWCityPacket packet;
        std::uint64_t edition = 0;
        TimePoint made_at;
        TimePoint wanted_at;
        bool is_old = false;
    };

    [[nodiscard]] const Sheet& sheet_of(const land::CityPlace& place, const land::LandBooks& books,
                                        TimePoint now);
    void renew(const land::CityPlace& place);
    void renew_cities_of(const land::LandOwner& owner, const land::LandBooks& books);
    void forget_unwanted(TimePoint now);

    std::map<land::CityPlace, Sheet> sheets_;
    /// Changes name cities by id, also those that are no more.
    std::unordered_map<AreaId, land::CityPlace, land::KeyHash> places_;
    std::uint64_t last_edition_ = 0;
    TimePoint cleared_at_{};
};

}  // namespace vw::server
