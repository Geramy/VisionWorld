#include <VWStorage/Postgres/DatabaseError.hpp>

namespace vw::storage {

DatabaseError::Kind DatabaseError::kind_of(std::string_view state) {
    // A key that exists already, or a row that another one refers to.
    if (state == "23505" || state == "23503") {
        return Kind::Overtaken;
    }
    // No connection, not enough memory or disk, shutting down, waited too long, a
    // deadlock, or a copy that cannot be written to while the main one changes.
    for (const std::string_view start : {"08", "53", "57", "40", "55P03", "25006"}) {
        if (state.starts_with(start)) {
            return Kind::TryAgain;
        }
    }
    return state.empty() ? Kind::TryAgain : Kind::Refused;
}

}  // namespace vw::storage
