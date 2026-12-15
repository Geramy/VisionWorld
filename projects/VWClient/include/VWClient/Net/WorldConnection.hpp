#pragma once

#include <VWClient/App/ServerSetting.hpp>
#include <VWClient/Net/AppDoor.hpp>
#include <VWClient/Net/ConnectionReport.hpp>
#include <VWClientCore/Files/FileLink.hpp>
#include <VWClientCore/Chat/ChatLink.hpp>
#include <VWClientCore/Friends/FriendsLink.hpp>
#include <VWClientCore/Inventory/InventoryLink.hpp>
#include <VWClientCore/Land/LandSnapshot.hpp>
#include <VWClientCore/Look/LookLink.hpp>
#include <VWClientCore/Map/CityMap.hpp>
#include <VWClientCore/Map/LandSurvey.hpp>
#include <VWClientCore/Neighbours/NeighbourLink.hpp>
#include <VWClientCore/Net/AwayLink.hpp>
#include <VWClientCore/Loose/LooseLink.hpp>
#include <VWClientCore/Loose/LoosePlay.hpp>
#include <VWClientCore/Ownership/LandLink.hpp>
#include <VWClientCore/Ownership/RightsLink.hpp>
#include <VWClientCore/Scripting/ScriptLink.hpp>
#include <VWClientCore/Speech/Remark.hpp>
#include <VWClientCore/Things/ThingsLink.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/World/AvatarSnapshot.hpp>
#include <VWClientCore/World/TravelLink.hpp>
#include <VWClientCore/World/WorldStance.hpp>
#include <VWShared/Avatar/TrackedBody.hpp>
#include <VWShared/Weather/CloudWeather.hpp>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace vw::client {

/// Keeps the player connected to a server, on a thread of its own, and comes back
/// after a lost connection. The drawing thread never waits for it.
class WorldConnection {
public:
    using SharedReport = std::shared_ptr<std::atomic<ConnectionReport>>;

    /// Others see `display_name`; see DisplayName.
    WorldConnection(const ServerSetting::Door& door, std::string display_name,
                    SharedReport report, std::shared_ptr<TravelLink> travels,
                    std::shared_ptr<FriendsLink> friends, std::shared_ptr<ChatLink> chat,
                    std::shared_ptr<LookLink> looks, std::shared_ptr<InventoryLink> inventory,
                    std::shared_ptr<RightsLink> rights, std::shared_ptr<FileLink> files,
                    std::shared_ptr<AwayLink> away,
                    std::shared_ptr<LatestValue<bool>> companion_wish,
                    std::shared_ptr<ScriptLink> scripts = std::make_shared<ScriptLink>());

    /// While the server thinks about a wish to travel.
    [[nodiscard]] bool is_asking_to_travel() const { return travels_->is_asking(); }

    /// For the drawing thread. Null when there is nothing new.
    [[nodiscard]] const AvatarSnapshot* take_avatars() { return avatars_.take(); }
    /// What people nearby have said since the last call.
    [[nodiscard]] std::vector<Remark> take_remarks();
    /// All land that has arrived. Null when nothing came or went since the last call.
    /// For one thread, which need not be the drawing thread.
    [[nodiscard]] const LandSnapshot* take_land() { return lands_.take(); }
    /// What the large map shows. Empty when it closed.
    void show_map(const std::optional<MapView>& view) { map_views_.publish(view); }
    /// The far land that has arrived for it. Null when nothing came since the last call.
    [[nodiscard]] const LandSurvey::Tiles* take_overview() { return overviews_.take(); }
    /// The same for the far land around the player, for another thread.
    [[nodiscard]] const LandSurvey::Tiles* take_far_land() { return far_lands_.take(); }
    /// And for who may claim which city there.
    [[nodiscard]] const CityMap* take_city_map() {
        const auto* news = city_maps_.take();
        return news != nullptr ? &news->value() : nullptr;
    }
    /// The server's sky at about this moment. Null when it has not been heard of since
    /// the last call.
    [[nodiscard]] const CloudWeather* take_weather() { return weathers_.take(); }
    /// Where the server put the player. Null when it has not since the last call.
    [[nodiscard]] const wire::WorldPosition* take_correction() { return corrections_.take(); }
    /// The drawing thread asks, and takes the answers.
    [[nodiscard]] LandLink& land_link() { return land_link_; }
    /// For voices, which have a thread of their own.
    [[nodiscard]] const std::shared_ptr<NeighbourLink>& neighbours() const { return neighbours_; }
    /// What the server told about friends and groups.
    [[nodiscard]] FriendsLink::View friends() const { return friends_->view(); }
    [[nodiscard]] ThingsLink& things_link() { return things_link_; }
    /// What the player does with loose things, and what the server tells of them.
    [[nodiscard]] LooseLink& loose_link() { return loose_link_; }
    /// The loose world this device works out for itself, stepped from the drawing thread.
    [[nodiscard]] LoosePlay& loose_play() { return loose_play_; }
    /// For whoever needs files of the world, and may wait for them.
    [[nodiscard]] const std::shared_ptr<FileLink>& files() const { return files_; }
    [[nodiscard]] const std::shared_ptr<ScriptLink>& scripts_link() const { return scripts_; }
    /// Where they are in what they see of this visit; see AvatarSnapshot.
    void player_stands(std::uint32_t visit, const WorldStance& stance) {
        stances_.publish({visit, stance});
        away_->draws();
    }
    /// How the player holds their head and hands. While it is empty or nobody calls this,
    /// nothing is sent.
    void player_holds(const std::optional<avatar::TrackedBody>& body) { held_.publish(body); }
    /// For the log: somebody was drawn going against their way so many times more.
    void count_steps_back(std::uint32_t count) { steps_back_ += count; }

private:
    struct PlaceOfPlayer {
        std::uint32_t visit = 0;
        WorldStance stance;
    };

    void run(const std::stop_token& stop, AppDoor& door);
    /// Returns when the player leaves or the server is gone.
    void visit(const std::stop_token& stop, AwayLink::Stay& stay, AppDoor::Transport& transport);
    void show_nobody();
    void report(ConnectionState state, std::size_t others_in_view = 0);
    void report(const ConnectionReport& news);

    std::string display_name_;
    SharedReport report_;
    std::shared_ptr<TravelLink> travels_;
    std::shared_ptr<FriendsLink> friends_;
    std::shared_ptr<ChatLink> chat_;
    std::shared_ptr<LookLink> looks_;
    std::shared_ptr<InventoryLink> inventory_;
    std::shared_ptr<RightsLink> rights_;
    std::shared_ptr<FileLink> files_;
    std::shared_ptr<AwayLink> away_;
    std::shared_ptr<LatestValue<bool>> companion_wish_;
    std::shared_ptr<ScriptLink> scripts_;
    LandLink land_link_;
    std::shared_ptr<NeighbourLink> neighbours_ = std::make_shared<NeighbourLink>();
    ThingsLink things_link_;
    LooseLink loose_link_;
    /// Made after loose_link_, which it works through.
    LoosePlay loose_play_;
    LatestValue<AvatarSnapshot> avatars_;
    RemarkBox speech_;
    LatestValue<LandSnapshot> lands_;
    LatestValue<std::optional<MapView>> map_views_;
    LatestValue<LandSurvey::Tiles> overviews_;
    LatestValue<LandSurvey::Tiles> far_lands_;
    LatestValue<std::optional<CityMap>> city_maps_;
    LatestValue<CloudWeather> weathers_;
    LatestValue<wire::WorldPosition> corrections_;
    LatestValue<PlaceOfPlayer> stances_;
    LatestValue<std::optional<avatar::TrackedBody>> held_;
    std::atomic<std::uint32_t> steps_back_ = 0;
    /// Only the network thread uses these.
    std::optional<PlaceOfPlayer> stance_;
    std::uint32_t visit_number_ = 0;
    std::optional<ConnectionState> logged_state_;

    /// Last, so it stops before the rest goes away.
    std::jthread thread_;
};

}  // namespace vw::client
