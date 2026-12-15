#include <VWClient/Net/WorldConnection.hpp>

#include <VWClient/Debug/ArrivalLog.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Look/SkinShelf.hpp>
#include <VWClient/Net/WayBack.hpp>
#include <VWClientCore/Chat/ChatErrand.hpp>
#include <VWClientCore/Files/FileErrand.hpp>
#include <VWClientCore/Friends/FriendsErrand.hpp>
#include <VWClientCore/Inventory/InventoryErrand.hpp>
#include <VWClientCore/Look/LookErrand.hpp>
#include <VWClientCore/Neighbours/NeighbourErrand.hpp>
#include <VWClientCore/Ownership/RightsErrand.hpp>
#include <VWClientCore/Scripting/ScriptErrand.hpp>
#include <VWClientCore/World/PoseSender.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <stdexcept>
#include <utility>

namespace vw::client {
namespace {

using Clock = std::chrono::steady_clock;

/// A server that connects but never lets the player in speaks another version.
constexpr std::chrono::seconds kWelcomeTimeout{5};

constexpr std::uint16_t kPollsPerSecond = 60;
constexpr std::uint32_t kPollsPerMove = 2;

std::uint32_t milliseconds_between(TimePoint from, TimePoint to) {
    return static_cast<std::uint32_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(to - from).count());
}

void pass_on(auto news, auto& link) {
    if (news) {
        link.publish(*std::move(news));
    }
}

}  // namespace

WorldConnection::WorldConnection(const ServerSetting::Door& door, std::string display_name,
                                 SharedReport report, std::shared_ptr<TravelLink> travels,
                                 std::shared_ptr<FriendsLink> friends, std::shared_ptr<ChatLink> chat,
                                 std::shared_ptr<LookLink> looks, std::shared_ptr<InventoryLink> inventory,
                                 std::shared_ptr<RightsLink> rights, std::shared_ptr<FileLink> files,
                                 std::shared_ptr<AwayLink> away,
                                 std::shared_ptr<LatestValue<bool>> companion_wish,
                                 std::shared_ptr<ScriptLink> scripts)
    : display_name_(std::move(display_name)), report_(std::move(report)), travels_(std::move(travels)),
      friends_(std::move(friends)), chat_(std::move(chat)), looks_(std::move(looks)),
      inventory_(std::move(inventory)), rights_(std::move(rights)), files_(std::move(files)),
      away_(std::move(away)), companion_wish_(std::move(companion_wish)),
      scripts_(scripts ? std::move(scripts) : std::make_shared<ScriptLink>()),
      loose_play_(loose_link_) {
    if (!door.door) {
        this->report(door.reason_if_alone);
        return;
    }
    this->report(ConnectionState::Connecting);
    thread_ = std::jthread{
        [this, way_in = door.door](const std::stop_token& stop) { run(stop, *way_in); }};
}

std::vector<Remark> WorldConnection::take_remarks() {
    std::vector<Remark> remarks;
    while (auto remark = speech_.take()) {
        remarks.push_back(*std::move(remark));
    }
    return remarks;
}

void WorldConnection::run(const std::stop_token& stop, AppDoor& door) {
    for (WayBack way_back; !stop.stop_requested();) {
        away_->wait_until_awake(stop);
        std::chrono::milliseconds before_next{};
        try {
            AwayLink::Stay stay{*away_};
            auto transport = door.open(stop);
            const auto entered_at = Clock::now();
            visit(stop, stay, transport);
            if (friends_->removal() == Removal::Underway) {
                // Before the app hears of it and closes the world, or they would come back
                // as the same person.
                friends_->note(door.forget_person() ? Removal::Done : Removal::DeviceIsLeft);
                report(ConnectionState::Removed);
                show_nobody();
                return;
            }
            if (logged_state_ == ConnectionState::AppTooOld ||
                logged_state_ == ConnectionState::Suspended ||
                logged_state_ == ConnectionState::OtherDevice) {
                show_nobody();
                return;
            }
            before_next = way_back.after_visit(Clock::now() - entered_at, stay.was_called_off());
        } catch (const std::runtime_error&) {
            if (stop.stop_requested()) {
                return;
            }
            const auto next = way_back.after_problem(*logged_state_);
            report(next.state);
            before_next = next.pause;
        }
        show_nobody();
        away_->pause(stop, before_next);
    }
}

void WorldConnection::visit(const std::stop_token& stop, AwayLink::Stay& stay,
                            AppDoor::Transport& transport) {
    stay.begin();
    WorldVisit visit{transport, AppDoor::Transport::kServer, visit_number_, display_name_};
    FriendsErrand friends{*friends_};
    ChatErrand chat{*chat_, speech_};
    SkinUpload skins{files_, [](const Sha256::Digest& skin) {
                         auto* const shelf = SkinShelf::of_this_device();
                         return shelf != nullptr ? shelf->files_of(skin) : std::vector<FileLink::Sending>{};
                     }};
    LookErrand looks{*looks_, skins};
    InventoryErrand inventory{*inventory_};
    RightsErrand rights{*rights_};
    ScriptErrand scripts{*scripts_};
    FileErrand files{*files_};
    NeighbourErrand neighbours{*neighbours_, *chat_};
    const auto started_at = Clock::now();
    auto moved_at = started_at;
    ArrivalLog arrivals;
    PoseSender poses;
    std::uint32_t polls = 0;
    // A wish from before the connection was there is too old.
    static_cast<void>(travels_->take_wish());
    static_cast<void>(companion_wish_->take());
    land_link_.begin_visit();
    things_link_.begin_visit();
    loose_link_.begin_visit();

    for (TickClock clock{kPollsPerSecond, started_at}; !stop.stop_requested();) {
        std::this_thread::sleep_until(clock.next_step_at());
        const auto now = Clock::now();
        static_cast<void>(clock.take_due_steps(now));
        ++polls;
        if (!stay.may_go_on(now)) {
            StartupLog::write("The app was away or the network is another one");
            report(ConnectionState::Connecting);
            break;
        }

        if (auto snapshot = visit.receive()) {
            report(ConnectionState::Connected, snapshot->avatars.size());
            arrivals.add_steps_back(steps_back_.exchange(0));
            arrivals.add(*snapshot, std::chrono::duration<double>(now - started_at).count());
            avatars_.publish(*std::move(snapshot));
        }
        visit.exchange_land(land_link_);
        if (const auto* spawn = companion_wish_->take()) {
            visit.request_companion(*spawn);
        }
        if (const auto* destination = travels_->take_wish()) {
            visit.travel_to(*destination);
        }
        if (const auto answer = visit.take_travel_answer()) {
            travels_->answer(*answer);
        }
        travels_->set_asking(visit.is_travelling());
        visit.run(friends);
        if (friends_->removal() == Removal::Underway) {
            return;
        }
        visit.run(chat);
        visit.run(looks);
        visit.run(inventory);
        visit.run(rights);
        visit.run(scripts);
        visit.run(neighbours);
        visit.run(things_link_);
        visit.run(loose_link_);
        visit.run(files);
        pass_on(visit.take_land(), lands_);
        if (auto overview = visit.take_overview()) {
            far_lands_.publish(*overview);
            overviews_.publish(*std::move(overview));
        }
        pass_on(visit.take_city_map(), city_maps_);
        if (const auto* view = map_views_.take()) {
            visit.show_map(*view);
        }
        // Not more often, or the clouds would tremble with every late message.
        if (polls % kPollsPerSecond == 0) {
            pass_on(visit.weather_at(now), weathers_);
        }
        pass_on(visit.take_correction(), corrections_);
        if (const auto why = ConnectionReport::refusal_at(visit.door())) {
            report(*why);
            return;
        }
        if (!transport.take_departed().empty()) {
            report(ConnectionState::Lost);
            return;
        }
        if (!visit.is_joined() && now - started_at > kWelcomeTimeout) {
            report(ConnectionState::NoAnswer);
            return;
        }

        if (const auto* stance = stances_.take()) {
            stance_ = *stance;
        }
        if (stance_ && stance_->visit == visit.number() && polls % kPollsPerMove == 0) {
            visit.stand(stance_->stance, std::chrono::duration<float>(now - moved_at).count(),
                        milliseconds_between(started_at, now));
            moved_at = now;
        }
        if (const auto* held = held_.take()) {
            if (const auto* body = poses.next(*held, std::chrono::duration<double>(now - started_at).count())) {
                visit.hold(*body, milliseconds_between(started_at, now));
            }
        }
        transport.flush();
    }
    visit.leave();
    transport.flush();
}

void WorldConnection::show_nobody() {
    AvatarSnapshot nobody;
    nobody.visit = ++visit_number_;
    avatars_.publish(std::move(nobody));
    travels_->set_asking(false);
}

void WorldConnection::report(ConnectionState state, std::size_t others_in_view) {
    report({.state = state, .others_in_view = static_cast<std::uint32_t>(others_in_view)});
}

void WorldConnection::report(const ConnectionReport& news) {
    if (logged_state_ != news.state) {
        logged_state_ = news.state;
        StartupLog::write(news.in_words());
    }
    report_->store(news);
}

}  // namespace vw::client
