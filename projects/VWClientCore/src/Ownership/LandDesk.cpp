#include <VWClientCore/Ownership/LandDesk.hpp>

#include <VWClientCore/Ownership/RequestWords.hpp>

namespace vw::client {
namespace {

constexpr float kLongSeconds = 3.0F;
constexpr float kLostSeconds = 60.0F;

}  // namespace

std::optional<LandNews> LandDesk::take_news() {
    while (const auto answer = link_.take_facts()) {
        if (observation_ && answer->number == observation_->first) {
            auto reply = std::move(observation_->second);
            observation_.reset();
            reply({.facts = answer->facts, .city = link_.city_at(answer->facts.city)});
        }
        if (answer->number == question_) {
            question_.reset();
            return LandNews{.facts = answer->facts, .city = link_.city_at(answer->facts.city)};
        }
    }
    return std::nullopt;
}

void LandDesk::request(const land::LandRequest& request) {
    if (const auto number = link_.ask(request)) {
        requests_.emplace(*number, Waiting{request});
    } else {
        tell_(what_became_of(request, land::Refusal::Busy));
    }
}

void LandDesk::take_answers(float seconds) {
    while (const auto answer = link_.take_answer()) {
        if (const auto request = requests_.extract(answer->number)) {
            tell_(what_became_of(request.mapped().request, answer->refusal));
        }
    }
    wait(seconds);
}

void LandDesk::wait(float seconds) {
    for (auto& [number, waiting] : requests_) {
        const bool was_short = waiting.seconds < kLongSeconds;
        waiting.seconds += seconds;
        if (was_short && waiting.seconds >= kLongSeconds) {
            tell_("Still saving that.");
        }
    }
    std::erase_if(requests_, [](const auto& one) { return one.second.seconds > kLostSeconds; });
}

}  // namespace vw::client
