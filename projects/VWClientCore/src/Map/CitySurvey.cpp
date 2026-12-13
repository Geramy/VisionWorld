#include <VWClientCore/Map/CitySurvey.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <utility>

namespace vw::client {
namespace {

/// From the middle of a city to the furthest that lies in it.
constexpr auto kToCornerMetres = 725.0F;
static_assert(MapView::kFurthestMetres * 1.25F + kToCornerMetres < land::CityUses::kMostMetres);

}  // namespace

std::optional<CityQuestion> CitySurvey::next(TimePoint now) {
    if (!view_ || (asked_at_ && now - *asked_at_ < kTimeToWait)) {
        return std::nullopt;
    }
    if (knows_all() && answered_at_ && now - *answered_at_ < kTimeToTrust) {
        return std::nullopt;
    }
    asked_at_ = now;
    // A little more than the map shows, so that it can move.
    constexpr auto kMore = 1.25F;
    asked_ = CityQuestion{view_->middle(),
                          static_cast<std::uint32_t>(view_->reach() * kMore + kToCornerMetres)};
    return asked_;
}

void CitySurvey::take(Uses answer, TimePoint now) {
    uses_ = std::move(answer);
    answered_at_ = now;
}

bool CitySurvey::knows_all() const {
    return uses_ && metres_between(asked_->around, view_->middle()) + view_->reach() + kToCornerMetres <=
                        static_cast<float>(asked_->metres);
}

}  // namespace vw::client
