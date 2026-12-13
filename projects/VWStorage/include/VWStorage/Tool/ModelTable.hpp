#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWStorage/Postgres/Connection.hpp>

#include <optional>
#include <string>
#include <vector>

namespace vw::storage {

/// What someone imported and which painted skin they wear, for the people who decide about a report.
class ModelTable {
public:
    /// `connection` must outlive this.
    explicit ModelTable(Connection& connection) : connection_(connection) {}

    /// One line for each file, the newest first, and one for the skin. Throws DatabaseError when it fails.
    [[nodiscard]] std::vector<std::string> lines_about(PersonId person);

private:
    [[nodiscard]] std::optional<std::string> skin_of(PersonId person);

    Connection& connection_;
};

}  // namespace vw::storage
