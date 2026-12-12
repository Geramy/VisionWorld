#include <VWClientCore/Ownership/LandDesk.hpp>

namespace vw::client {

std::optional<LandNews> LandDesk::take_news() {
    while (const auto answer = link_.take_facts()) {
        if (answer->number == question_) {
            question_.reset();
            return LandNews{.facts = answer->facts, .city = link_.city_at(answer->facts.city)};
        }
    }
    return std::nullopt;
}

void LandDesk::request(const land::LandRequest& request) {
    if (const auto number = link_.ask(request)) {
        requests_.emplace(*number, request);
    } else {
        on_outcome_(request, land::Refusal::Busy);
    }
}

void LandDesk::take_answers() {
    while (const auto answer = link_.take_answer()) {
        if (const auto request = requests_.extract(answer->number)) {
            on_outcome_(request.mapped(), answer->refusal);
        }
    }
}

}  // namespace vw::client
