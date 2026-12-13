#include <VWClient/Net/WorldConnection.hpp>

#include <VWClient/Debug/ArrivalLog.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Chat/ChatErrand.hpp>
#include <VWClientCore/Friends/FriendsErrand.hpp>
#include <VWClientCore/Inventory/InventoryErrand.hpp>
#include <VWClientCore/Look/LookErrand.hpp>
#include <VWClientCore/Net/NetworkAway.hpp>
#include <VWClientCore/Net/ReturnPause.hpp>
#include <VWClientCore/Net/WorldBusy.hpp>
#include <VWClientCore/Neighbours/NeighbourErrand.hpp>
#include <VWClientCore/Ownership/RightsErrand.hpp>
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

}  // namespace

WorldConnection::WorldConnection(const ServerSetting::Door& door, std::string display_name,
                                 SharedReport report, std::shared_ptr<TravelLink> travels,
                                 std::shared_ptr<FriendsLink> friends,
                                 std::shared_ptr<ChatLink> chat, std::shared_ptr<LookLink> looks,
                                 std::shared_ptr<InventoryLink> inventory,
                                 std::shared_ptr<RightsLink> rights, std::shared_ptr<AwayLink> away)
    : display_name_(std::move(display_name)),
      report_(std::move(report)),
      travels_(std::move(travels)),
      friends_(std::move(friends)),
      chat_(std::move(chat)),
      looks_(std::move(looks)),
      inventory_(std::move(inventory)),
      rights_(std::move(rights)),
      away_(std::move(away)) {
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
    for (ReturnPause wait; !stop.stop_requested();) {
        away_->wait_until_awake(stop);
        std::chrono::milliseconds before_next{};
        try {
            AwayLink::Stay stay{*away_};
            auto transport = door.open();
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
            before_next = stay.was_called_off() ? wait.after_break()
                                                : wait.after_visit(Clock::now() - entered_at);
        } catch (const WorldBusy& error) {
            StartupLog::write(error.what());
            report(ConnectionState::Busy);
            before_next = wait.after_busy();
        } catch (const NetworkAway& error) {
            if (logged_state_ != ConnectionState::NoAnswer) {
                StartupLog::write(error.what());
            }
            report(ConnectionState::NoAnswer);
            before_next = ReturnPause::after_no_network();
        } catch (const std::runtime_error& error) {
            StartupLog::write(error.what());
            report(ConnectionState::NoAnswer);
            before_next = wait.after_failure();
        }
        show_nobody();
        away_->pause(stop, before_next);
    }
}

void WorldConnection::visit(const std::stop_token& stop, AwayLink::Stay& stay,
                            AppDoor::Transport& transport) {
    constexpr auto kServer = AppDoor::Transport::kServer;
    stay.begin();
    WorldVisit visit{transport, kServer, visit_number_, display_name_};
    FriendsErrand friends{*friends_};
    ChatErrand chat{*chat_, speech_};
    LookErrand looks{*looks_};
    InventoryErrand inventory{*inventory_};
    RightsErrand rights{*rights_};
    NeighbourErrand neighbours{*neighbours_, *chat_};
    const auto started_at = Clock::now();
    auto moved_at = started_at;
    ArrivalLog arrivals;
    PoseSender poses;
    std::uint32_t polls = 0;
    // A wish from before the connection was there is too old.
    static_cast<void>(travels_->take_wish());
    land_link_.begin_visit();
    things_link_.begin_visit();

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
            arrivals.add(*snapshot, std::chrono::duration<double>(now - started_at).count());
            avatars_.publish(*std::move(snapshot));
        }
        visit.exchange_land(land_link_);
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
        visit.run(neighbours);
        visit.run(things_link_);
        if (auto land = visit.take_land()) {
            lands_.publish(*std::move(land));
        }
        if (auto overview = visit.take_overview()) {
            far_lands_.publish(*overview);
            overviews_.publish(*std::move(overview));
        }
        if (const auto* view = map_views_.take()) {
            visit.show_map(*view);
        }
        // Not more often, or the clouds would tremble with every late message.
        if (polls % kPollsPerSecond == 0) {
            if (auto weather = visit.weather_at(now)) {
                weathers_.publish(*std::move(weather));
            }
        }
        if (const auto place = visit.take_correction()) {
            corrections_.publish(*place);
        }
        if (const auto& term = visit.door().suspension()) {
            report(ConnectionReport::suspended(*term));
            return;
        }
        if (visit.door().is_on_other_device()) {
            report(ConnectionState::OtherDevice);
            return;
        }
        if (visit.door().is_app_too_old() || visit.door().is_server_too_old()) {
            report(visit.door().is_app_too_old() ? ConnectionState::AppTooOld
                                                 : ConnectionState::ServerTooOld);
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
