#include <VWStorage/Tool/ReportPrinter.hpp>

#include <array>
#include <cstddef>
#include <ctime>
#include <utility>

namespace vw::storage {
namespace {

constexpr std::array kReasons{"insults", "threats", "sexual",
                              "a child in danger", "advertising", "other",
                              "their name", "how they behave"};
constexpr std::array kPlaces{"nearby", "to the reporter", "to a group"};

std::string time_of(std::int64_t milliseconds) {
    const auto seconds = static_cast<std::time_t>(milliseconds / 1'000);
    std::tm parts{};
    gmtime_r(&seconds, &parts);
    std::array<char, 32> text{};
    const auto length = std::strftime(text.data(), text.size(), "%Y-%m-%d %H:%M UTC", &parts);
    return {text.data(), length};
}

/// Lines of the message stay apart from lines of the report.
std::string indented(const std::string& text) {
    std::string result = "    ";
    for (const auto letter : text) {
        result += letter;
        result += letter == '\n' ? "    " : "";
    }
    return result + "\n";
}

}  // namespace

std::string ReportPrinter::text_of(const land::FiledReport& filed) {
    const auto& report = filed.report;
    const auto reason = static_cast<std::size_t>(report.reason) - 1;
    auto text = "Report " + std::to_string(static_cast<std::uint64_t>(filed.id)) + " of " +
                time_of(filed.made_at_ms) + ": " + kReasons.at(reason) + "\n  by person " +
                std::to_string(static_cast<std::uint64_t>(filed.reporter)) + " about person " +
                std::to_string(static_cast<std::uint64_t>(report.person)) + ", " + filed.name + "\n";
    for (const auto& message : report.messages) {
        text += "  " + message.name + ", " + time_of(message.sent_at_ms) + ", " +
                kPlaces.at(message.audience.index()) + ":\n" + indented(message.text);
    }
    if (report.messages.empty()) {
        text += "  without messages\n";
    }
    return text;
}

}  // namespace vw::storage
