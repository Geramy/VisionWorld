#pragma once

#include <VWLand/Mail/FiledReport.hpp>
#include <VWStorage/Postgres/Connection.hpp>

#include <cstdint>
#include <vector>

namespace vw::storage {

/// The reports in the database. Everything throws DatabaseError when it fails.
class ReportShelf {
public:
    /// `connection` must outlive this.
    explicit ReportShelf(Connection& connection) : connection_(connection) {}

    /// Filing the same one again does nothing.
    void file(const land::FiledReport& filed);

    /// Those about danger first, then the oldest.
    [[nodiscard]] std::vector<land::FiledReport> all();

    /// Forgets a report that someone has dealt with. False when there is none.
    bool close(MessageId id);
    void forget_before(std::int64_t made_before_ms);

private:
    Connection& connection_;
};

}  // namespace vw::storage
