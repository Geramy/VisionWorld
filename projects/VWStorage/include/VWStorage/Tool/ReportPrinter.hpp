#pragma once

#include <VWLand/Mail/FiledReport.hpp>

#include <string>

namespace vw::storage {

/// Writes a report down for the people who decide about it.
struct ReportPrinter {
    [[nodiscard]] static std::string text_of(const land::FiledReport& filed);
};

}  // namespace vw::storage
