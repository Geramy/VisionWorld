#pragma once

#include <VWShared/Chat/Report.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>
#include <string>

namespace vw::land {

/// A report as it is kept. Its messages are proven to be what the reporter received.
struct FiledReport {
    MessageId id{};
    PersonId reporter{};
    /// Milliseconds since 1970.
    std::int64_t made_at_ms = 0;
    /// What the server knew the reported person as.
    std::string name;
    chat::Report report;
};

}  // namespace vw::land
