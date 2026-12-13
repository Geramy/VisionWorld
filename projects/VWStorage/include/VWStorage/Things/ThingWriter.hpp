#pragma once

#include <VWLand/Storage/LandChanges.hpp>
#include <VWStorage/Postgres/Connection.hpp>

namespace vw::storage {

/// Writes what changed about things, inside the caller's transaction and under the versions
/// of their cities.
class ThingWriter {
public:
    explicit ThingWriter(Connection& connection) : connection_(connection) {}

    /// Before cities go, as they would take their things along.
    void take_away(const land::LandChanges& changes);
    /// After new cities are there.
    void put(const land::LandChanges& changes);

private:
    Connection& connection_;
};

}  // namespace vw::storage
