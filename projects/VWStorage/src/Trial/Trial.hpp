#pragma once

#include <VWLand/Office/AreaCommands.hpp>
#include <VWLand/Office/LandOffice.hpp>
#include <VWLand/Office/ThingCommands.hpp>
#include <VWLand/Storage/ThreadedJournal.hpp>
#include <VWStorage/Land/PostgresLandStore.hpp>

#include <cstdint>

namespace vw::storage {

/// Puts a real database to the test, also while something is being killed.
class Trial {
public:
    explicit Trial(const DatabaseAddress& address);

    /// Makes `count` cities with a thing in each, or fewer when told to stop with SIGTERM, and
    /// prints the id of each city and thing once it counts as stored.
    int storm(std::int64_t count);
    /// Reads what `storm` printed and looks for all of it in the database.
    int verify();
    /// Stores `cities` with `parcels` and `things` in each, and prints how long loading them takes.
    int measure(std::int64_t cities, std::int32_t parcels, std::int32_t things);

private:
    using Journal = land::ThreadedJournal<PostgresLandStore>;
    using Office = land::LandOffice<Journal>;

    static constexpr std::uint16_t kServer = 1;

    /// Waits for the database if need be.
    [[nodiscard]] land::LandChanges load();

    PostgresLandStore store_;
};

}  // namespace vw::storage
