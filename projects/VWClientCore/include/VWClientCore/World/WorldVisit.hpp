#pragma once

#include <VWClientCore/Land/LandGround.hpp>
#include <VWClientCore/Land/LandSnapshot.hpp>
#include <VWClientCore/Map/CityMap.hpp>
#include <VWClientCore/Map/CitySurvey.hpp>
#include <VWClientCore/Map/LandSurvey.hpp>
#include <VWClientCore/Movement/Footing.hpp>
#include <VWClientCore/Ownership/LandLink.hpp>
#include <VWClientCore/World/AvatarSnapshot.hpp>
#include <VWClientCore/World/WorldStance.hpp>
#include <VWClientCore/World/TravelLink.hpp>
#include <VWClientCore/World/WorldClient.hpp>
#include <VWShared/Core/Protocol.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <chrono>
#include <concepts>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace vw::client {

/// One stay on a server by someone in a headset. It knows places in the world only, not
/// what the app measures from.
template <typename Transport>
class WorldVisit {
public:
    /// `visits` counts them all, as places and times of different ones do not compare.
    /// To travel begins a new one. It must outlive this.
    WorldVisit(Transport& transport, PeerId server, std::uint32_t& visits,
               const std::string& display_name)
        : client_(transport, server), visits_(visits), number_(++visits) {
        client_.join(display_name);
    }

    /// Takes in what the server sent. Returns the others when there is news of them.
    [[nodiscard]] std::optional<AvatarSnapshot> receive() {
        return receive(&std::chrono::steady_clock::now);
    }
    /// With another clock than that of the system, for tests.
    template <std::invocable Clock>
    [[nodiscard]] std::optional<AvatarSnapshot> receive(const Clock& clock) {
        const auto known = client_.update_count();
        client_.receive(clock);
        if (client_.is_joined() && !start_) {
            start_ = client_.own()->position();
            start_yaw_ = client_.own()->yaw();
            height_ = height_of(*start_);
        }
        take_in_answer();
        take_in_land();
        survey_land();
        survey_cities(std::chrono::steady_clock::now());
        if (client_.update_count() == known) {
            return std::nullopt;
        }
        AvatarSnapshot snapshot{number_, client_.newest_tick(), client_.tick_rate_hz(), *start_, {}};
        snapshot.start_yaw = start_yaw_;
        snapshot.me = client_.player();
        for (const auto& [player, avatar] : client_.others().in_view()) {
            const bool is_blocked = client_.known().has_blocked(player);
            snapshot.avatars.push_back(avatar);
            const auto companion = client_.others().companion_of(player);
            if (companion != CompanionRole::None) {
                snapshot.companions.emplace(player, companion);
            }
            snapshot.names.push_back(is_blocked ? "" : client_.others().name_of(player));
            snapshot.looks.push_back(is_blocked ? nullptr : client_.known().looks.of(player));
            if (is_blocked) {
                snapshot.blocked.insert(player);
            }
        }
        snapshot.sightings = client_.others().recent();
        snapshot.held = client_.others().recent_poses();
        return snapshot;
    }

    void request_companion(bool spawn) {
        if (client_.is_joined()) {
            client_.tell(packets::VWCompanionRequestPacket{spawn});
        }
    }

    /// See WorldClient::travel_to(). Once the server agrees, number() changes.
    void travel_to(const TravelLink::Destination& destination) {
        std::visit([this](const auto& where) { client_.travel_to(where); }, destination);
    }
    [[nodiscard]] bool is_travelling() const { return client_.is_travelling(); }
    /// The server's answer, once.
    [[nodiscard]] std::optional<packets::TravelResult> take_travel_answer() {
        return std::exchange(travel_answer_, std::nullopt);
    }

    /// Which visit the places now belong to.
    [[nodiscard]] std::uint32_t number() const { return number_; }

    /// Tells the server where the player is now. `seconds` is the time since the
    /// last call. The feet are on the server's land, or as high as they were where
    /// none has arrived. Does nothing before the server has let the player in.
    void stand(const WorldStance& stance, float seconds, std::uint32_t client_time_ms) {
        if (start_) {
            const LandGround ground{client_.land(), Scene{stance.place}};
            height_ = Footing{ground}.height_at(0.0F, 0.0F).value_or(height_);
            const auto place = at_height(stance.place, height_ + stance.metres_up);
            client_.move_by(offset_between(client_.own()->position(), place), seconds,
                            client_time_ms, stance.yaw, stance.second_jump);
        }
    }

    /// Tells the server how the player holds their head and hands.
    void hold(const avatar::TrackedBody& body, std::uint32_t client_time_ms) { client_.hold(body, client_time_ms); }

    /// All land that is there now. Empty when nothing came or went since the last call.
    [[nodiscard]] std::optional<LandSnapshot> take_land() {
        return std::exchange(has_new_land_, false) ? std::optional{LandSnapshot{number_, client_.land()}}
                                                     : std::nullopt;
    }

    /// What the large map shows, so that the land there is asked for. Empty while closed.
    void show_map(const std::optional<MapView>& view) {
        survey_.look_at(view);
        city_survey_.look_at(view);
    }

    /// Which cities are free and which are not. Empty when nothing came since the last call.
    [[nodiscard]] std::optional<CityMap> take_city_map() {
        const auto& land = client_.known().land;
        const auto has_new_own = own_land_mapped_ != land.own_land_change_count();
        if (!city_survey_.uses() || !(has_new_cities_ || has_new_own)) {
            return std::nullopt;
        }
        has_new_cities_ = false;
        own_land_mapped_ = land.own_land_change_count();
        return CityMap::of(*city_survey_.uses(), *land.own_land());
    }

    /// The far land that is there now. Empty when nothing came since the last call.
    [[nodiscard]] std::optional<LandSurvey::Tiles> take_overview() {
        if (survey_.change_count() == overviews_taken_) {
            return std::nullopt;
        }
        overviews_taken_ = survey_.change_count();
        return survey_.tiles();
    }

    /// The server's sky at this moment. Empty before it has described it.
    [[nodiscard]] std::optional<CloudWeather> weather_at(TimePoint now) const {
        return client_.weather_at(now);
    }

    /// Where the server put the player, when it did not believe their moves. Empty
    /// when it has not since the last call.
    [[nodiscard]] std::optional<wire::WorldPosition> take_correction() {
        if (client_.correction_count() == corrections_taken_) {
            return std::nullopt;
        }
        corrections_taken_ = client_.correction_count();
        return client_.own()->position();
    }

    /// Passes on what the player asks about land, and what the server says about it. To be
    /// called after each receive(), with a link whose begin_visit() was called.
    void exchange_land(LandLink& link) { link.exchange_with(client_); }

    /// Lets an errand talk to the server. Call it after receive().
    void run(auto& errand) { errand.run(client_); }

    void leave() { client_.leave(); }

    [[nodiscard]] bool is_joined() const { return client_.is_joined(); }
    [[nodiscard]] const ClosedDoor& door() const { return client_.known().door; }
    [[nodiscard]] std::size_t others_in_view() const { return client_.others().in_view().size(); }

private:
    void take_in_answer() {
        const auto answer = client_.take_travel_answer();
        if (!answer) {
            return;
        }
        travel_answer_ = answer->result();
        if (answer->result() == packets::TravelResult::Granted) {
            start_ = client_.own()->position();
            start_yaw_.reset();
            number_ = ++visits_;
            corrections_taken_ = client_.correction_count();
            height_ = height_of(*start_);
            has_new_land_ = true;
        }
    }

    void take_in_land() {
        if (start_ && client_.land_change_count() != land_changes_) {
            land_changes_ = client_.land_change_count();
            has_new_land_ = true;
        }
    }

    void survey_land() {
        if (const auto answer = client_.take_overview()) {
            survey_.take(*answer);
        }
        if (start_) {
            survey_.stand_at(client_.own()->position());
        }
        if (client_.awaits_overview()) {
            return;
        }
        if (const auto question = survey_.next()) {
            client_.ask_overview(question->tile, question->known_version);
        }
    }

    void survey_cities(TimePoint now) {
        if (auto uses = client_.known().land.take_city_uses()) {
            city_survey_.take(std::move(uses), now);
            has_new_cities_ = true;
        }
        if (!client_.is_joined()) {
            return;
        }
        if (const auto square = city_survey_.next(now)) {
            client_.ask(*square);
        }
    }

    WorldClient<Transport> client_;
    std::uint32_t& visits_;
    std::uint32_t number_;
    std::optional<wire::WorldPosition> start_;
    std::optional<float> start_yaw_;
    std::uint32_t corrections_taken_ = 0;
    std::optional<packets::TravelResult> travel_answer_;
    LandSurvey survey_;
    CitySurvey city_survey_;
    bool has_new_cities_ = false;
    std::uint64_t own_land_mapped_ = 0;
    std::uint64_t overviews_taken_ = 0;
    std::uint64_t land_changes_ = 0;
    bool has_new_land_ = false;
    float height_ = 0.0F;
};

}  // namespace vw::client
