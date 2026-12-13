#include <VWClientCore/Ownership/RightsErrand.hpp>

#include <VWClientCore/Ownership/LandWords.hpp>

namespace vw::client {

void RightsErrand::hear(const packets::VWLandAccessPacket& packet) {
    const auto question = questions_.front();
    questions_.pop_front();
    asked_.reset();
    if (const auto refusal = packet.refusal()) {
        question.wanted ? link_.tell(in_words(*refusal)) : link_.tell_problem(in_words(*refusal));
        return;
    }
    // Otherwise what the player just changed would change back for a moment.
    if (from_page_.are_done()) {
        link_.show(packet.access());
    }
    if (question.wanted) {
        let_in(*question.wanted, packet.access());
    }
}

void RightsErrand::let_in(Visitors visitors, const land::LandAccess& access) {
    const auto requests = requests_for(access, visitors);
    if (requests.empty()) {
        link_.tell(in_words(visitors));
        return;
    }
    when_done_ = in_words(visitors);
    from_rows_.wanted.insert(from_rows_.wanted.end(), requests.begin(), requests.end());
}

void RightsErrand::hear(const packets::VWLandAnswerPacket& answer, Changes& changes) {
    changes.sent.erase(answer.request());
    const bool is_from_page = &changes == &from_page_;
    if (const auto refusal = answer.refusal()) {
        if (is_from_page) {
            link_.tell_problem(in_words(*refusal));
        } else {
            link_.tell(in_words(*refusal));
            when_done_.clear();
        }
    }
    if (!changes.are_done()) {
        return;
    }
    if (!is_from_page && !when_done_.empty()) {
        link_.tell(std::exchange(when_done_, {}));
    }
    look_again();
}

void RightsErrand::look_again() {
    if (const auto shown = link_.view()->place.area; shown != AreaId{}) {
        take(shown);
    }
}

}  // namespace vw::client
