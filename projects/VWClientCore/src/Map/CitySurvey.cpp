#include <VWClientCore/Map/CitySurvey.hpp>

#include <utility>

namespace vw::client {

std::optional<land::CitySquare> CitySurvey::next(TimePoint now) {
    if (!view_ || (asked_at_ && now - *asked_at_ < kTimeToWait)) {
        return std::nullopt;
    }
    if (knows_all() && answered_at_ && now - *answered_at_ < kTimeToTrust) {
        return std::nullopt;
    }
    asked_at_ = now;
    return land::CitySquare::around(land::CityPlace::containing(view_->middle()));
}

void CitySurvey::take(Uses answer, TimePoint now) {
    uses_ = std::move(answer);
    answered_at_ = now;
}

bool CitySurvey::knows_all() const {
    const auto knows = [this](const MapPoint& point) {
        return uses_->square.index_of(land::CityPlace::containing(view_->place_at(point)))
            .has_value();
    };
    return uses_ && knows({-1, 1}) && knows({1, -1});
}

}  // namespace vw::client
