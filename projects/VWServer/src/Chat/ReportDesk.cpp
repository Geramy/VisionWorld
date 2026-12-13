#include <VWServer/Chat/ReportDesk.hpp>

#include <VWServer/Chat/NewMessage.hpp>

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::server {

namespace {

std::string name_of(PersonId number, const land::LandBooks& books) {
    const auto* person = books.people.people().find(number);
    return person != nullptr ? person->name : std::string{};
}

std::optional<land::FiledReport::Import> import_of(const things::Thing& thing,
                                                   const land::LandBooks& books) {
    const auto& look = thing.form.model;
    const auto* model = look ? books.models.find(look->file) : nullptr;
    return model != nullptr ? std::optional{land::FiledReport::Import{
                                  model->key(), model->importer, name_of(model->importer, books)}}
                            : std::nullopt;
}

}  // namespace

std::variant<land::FiledReport, chat::Refusal> ReportDesk::take(PersonId reporter,
                                                                 const chat::Report& report,
                                                                 const land::LandBooks& books,
                                                                 Sealer& sealer, TimePoint now) {
    if (reporter == PersonId{}) {
        return chat::Refusal::GuestsOnlyRead;
    }
    if (!limit_.allows(std::to_string(static_cast<std::uint64_t>(reporter)), now)) {
        return chat::Refusal::TooOften;
    }
    land::FiledReport filed{.id = NewMessage::random_id(),
                            .reporter = reporter,
                            .made_at_ms = NewMessage::milliseconds_now(),
                            .name = {},
                            .report = report};
    if (const auto* placed = books.things.things().find(report.thing)) {
        filed.report.person = placed->thing.owner;
        filed.import = import_of(placed->thing, books);
    }
    filed.name = name_of(filed.report.person, books);
    std::erase_if(filed.report.messages, [&](const chat::Message& message) {
        return message.from != filed.report.person || !sealer.is_genuine(message, reporter, now);
    });
    return filed;
}

}  // namespace vw::server
