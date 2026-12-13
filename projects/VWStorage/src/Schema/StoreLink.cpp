#include <VWStorage/Schema/StoreLink.hpp>

#include <VWStorage/Schema/SchemaUpdate.hpp>

namespace vw::storage {

Connection& StoreLink::open() {
    if (!connection_) {
        connection_.emplace(address_);
        if (const auto found = SchemaUpdate{*connection_}.version();
            found != SchemaUpdate::kVersion) {
            connection_.reset();
            throw DatabaseError{DatabaseError::Kind::TryAgain,
                                "The tables have version " + std::to_string(found) +
                                    ", but this server needs " +
                                    std::to_string(SchemaUpdate::kVersion) +
                                    ". Run vw_database update"};
        }
    }
    return *connection_;
}

void StoreLink::note(const std::string& problem) {
    if (problem != last_problem_ && report_) {
        report_(problem);
    }
    last_problem_ = problem;
}

}  // namespace vw::storage
