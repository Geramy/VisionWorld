#pragma once

#include <VWLand/Storage/LandChanges.hpp>
#include <VWStorage/Land/RowVersions.hpp>
#include <VWStorage/Land/VersionedRows.hpp>

#include <set>

namespace vw::storage {

/// Writes what changed about cities, parcels, the rights on them, states and countries,
/// inside the caller's transaction.
class LandWriter {
public:
    LandWriter(Connection& connection, RowVersions& versions)
        : connection_(connection), rows_(connection), versions_(versions) {}

    void write(const land::LandChanges& changes);

private:
    /// The cities of everything that changes, also of rights on areas that do not.
    [[nodiscard]] std::set<AreaId> touched_cities(const land::LandChanges& changes);
    void write_cities(const land::LandChanges& changes);
    /// Throws when a city that this server does not know of lies there.
    void expect_free(const land::CityPlace& place);
    void write(const land::LandArea& area);
    void write(const land::AccessList& list);
    void write(const land::Changes<land::Region>& regions);

    Connection& connection_;
    VersionedRows rows_;
    RowVersions& versions_;
};

}  // namespace vw::storage
