#include <VWStorage/Tool/ReportPrinter.hpp>

#include <VWFiles/Shelf/FileName.hpp>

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

template <typename Id>
std::string number_of(Id id) {
    return std::to_string(static_cast<std::uint64_t>(id));
}

std::string about_thing(const land::FiledReport& filed) {
    const auto& report = filed.report;
    auto text = "  about thing " + number_of(report.thing) + "\n";
    if (filed.import) {
        const auto& [model, importer, name] = *filed.import;
        text += "    from file " + files::FileName::of(model) + "\n    brought by person " +
                number_of(importer) + ", " + name + "\n  to take the file away from everybody: " +
                "take-model " + files::FileName::of(model) + "\n";
    }
    return text + "  to send the thing home: take-thing " + number_of(report.thing) +
           "\n  to hide all that its owner has built: hide-things " + number_of(report.person) +
           "\n";
}

}  // namespace

std::string ReportPrinter::text_of(const land::FiledReport& filed) {
    const auto& report = filed.report;
    const auto reason = static_cast<std::size_t>(report.reason) - 1;
    auto text = "Report " + number_of(filed.id) + " of " +
                time_of(filed.made_at_ms) + ": " + kReasons.at(reason) + "\n  by person " +
                number_of(filed.reporter) + " about person " +
                number_of(report.person) + ", " + filed.name + "\n";
    for (const auto& message : report.messages) {
        text += "  " + message.name + ", " + time_of(message.sent_at_ms) + ", " +
                kPlaces.at(message.audience.index()) + ":\n" + indented(message.text);
    }
    if (report.thing != ThingId{}) {
        return text + about_thing(filed);
    }
    if (report.messages.empty()) {
        text += "  without messages\n";
    }
    return text;
}

}  // namespace vw::storage
