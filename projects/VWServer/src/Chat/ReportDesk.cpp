#include <VWServer/Chat/ReportDesk.hpp>

#include <VWServer/Chat/NewMessage.hpp>

#include <string>
#include <utility>
#include <vector>

namespace vw::server {

std::variant<land::FiledReport, chat::Refusal> ReportDesk::take(PersonId reporter,
                                                                 const chat::Report& report,
                                                                 const land::People& people,
                                                                 Sealer& sealer, TimePoint now) {
    if (reporter == PersonId{}) {
        return chat::Refusal::GuestsOnlyRead;
    }
    if (!limit_.allows(std::to_string(static_cast<std::uint64_t>(reporter)), now)) {
        return chat::Refusal::TooOften;
    }
    const auto* person = people.people().find(report.person);
    land::FiledReport filed{.id = NewMessage::random_id(),
                            .reporter = reporter,
                            .made_at_ms = NewMessage::milliseconds_now(),
                            .name = person != nullptr ? person->name : std::string{},
                            .report = report};
    std::erase_if(filed.report.messages, [&](const chat::Message& message) {
        return message.from != report.person || !sealer.is_genuine(message, reporter, now);
    });
    return filed;
}

}  // namespace vw::server
