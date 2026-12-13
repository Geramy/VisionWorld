#pragma once

#include <VWLand/Storage/LandChanges.hpp>
#include <VWStorage/Postgres/Connection.hpp>

namespace vw::storage {

/// Reads all things that stand on land.
class ThingLoader {
public:
    explicit ThingLoader(Connection& connection) : connection_(connection) {}

    /// `all` must have the cities already.
    void load(land::LandChanges& all);

private:
    Connection& connection_;
};

}  // namespace vw::storage
