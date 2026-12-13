#pragma once

#include <VWShared/Chat/Report.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/Sha256.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace vw::land {

/// A report as it is kept. Its messages are proven to be what the reporter received.
struct FiledReport {
    /// The file that a thing looks like, and who brought that first.
    struct Import {
        [[nodiscard]] bool operator==(const Import&) const = default;

        Sha256::Digest model{};
        PersonId importer{};
        std::string importer_name{};
    };

    MessageId id{};
    PersonId reporter{};
    /// Milliseconds since 1970.
    std::int64_t made_at_ms = 0;
    /// What the server knew the reported person as.
    std::string name;
    chat::Report report;
    /// Empty when it is not about a thing, or that does not come from a file.
    std::optional<Import> import{};
};

}  // namespace vw::land
