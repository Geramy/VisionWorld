#pragma once

#include <VWLand/Storage/LandChanges.hpp>
#include <VWStorage/Land/RowVersions.hpp>
#include <VWStorage/Postgres/Connection.hpp>

namespace vw::storage {

/// Reads all cities, parcels, the rights on them, states and countries. The caller's
/// transaction must show one moment, or the tables may not fit together.
class LandLoader {
public:
    LandLoader(Connection& connection, RowVersions& versions)
        : connection_(connection), versions_(versions) {}

    void load(land::LandChanges& all);

private:
    void load_cities(land::AreaChanges& all);
    void load_areas(land::AreaChanges& all);
    void load_access(land::Changes<land::AccessList>& all);
    void load_regions(land::Changes<land::Region>& all);

    Connection& connection_;
    RowVersions& versions_;
};

}  // namespace vw::storage
