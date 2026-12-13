#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWStorage/Postgres/Connection.hpp>

#include <string>
#include <vector>

namespace vw::storage {

/// What someone put on land, for the people who decide about a report.
class ThingList {
public:
    /// `connection` must outlive this.
    explicit ThingList(Connection& connection) : connection_(connection) {}

    /// Whether it is hidden, and then one line for each thing, city by city. Throws
    /// DatabaseError when it fails.
    [[nodiscard]] std::vector<std::string> lines_about(PersonId person);

private:
    Connection& connection_;
};

}  // namespace vw::storage
