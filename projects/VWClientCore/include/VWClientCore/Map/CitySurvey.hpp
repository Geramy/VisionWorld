#pragma once

#include <VWClientCore/Map/MapView.hpp>
#include <VWClientCore/Ownership/CityQuestion.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Land/CityUses.hpp>

#include <chrono>
#include <memory>
#include <optional>

namespace vw::client {

/// Asks which cities there are while the large map is open, and again now and then, as
/// others claim land meanwhile.
class CitySurvey {
public:
    using Uses = std::shared_ptr<const land::CityUses>;

    static constexpr std::chrono::seconds kTimeToTrust{5};
    /// How long to wait for an answer, and between questions while the map moves.
    static constexpr std::chrono::milliseconds kTimeToWait{500};

    /// What the map shows now, or nothing while it is closed.
    void look_at(const std::optional<MapView>& view) { view_ = view; }

    /// What to ask now, which is then taken as asked.
    [[nodiscard]] std::optional<CityQuestion> next(TimePoint now);

    void take(Uses answer, TimePoint now);

    /// Null until something is known.
    [[nodiscard]] const Uses& uses() const { return uses_; }

private:
    [[nodiscard]] bool knows_all() const;

    std::optional<MapView> view_;
    /// What the last answer was about.
    std::optional<CityQuestion> asked_;
    Uses uses_;
    std::optional<TimePoint> asked_at_;
    std::optional<TimePoint> answered_at_;
};

}  // namespace vw::client
