#pragma once

#include <VWClientCore/Net/DoorRoom.hpp>
#include <VWClientCore/Net/DoorSteps.hpp>
#include <VWClientCore/Net/DoorTimes.hpp>
#include <VWClientCore/Net/NetworkAway.hpp>
#include <VWClientCore/Net/StillClosed.hpp>
#include <VWClientCore/Net/WorldBusy.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>
#include <string>
#include <thread>
#include <utility>

namespace vw::client {

/// Opens a door whose calls may never return. Each way in runs on a thread of its own. When
/// it makes no step for too long, the door is left behind as it is and the next way in
/// starts with a new one, as if the app had been started again. Nothing here ever waits
/// for a door that was left behind.
///
/// A Door has a Transport and a sleep(), which closes its sockets on any thread.
template <typename Door>
class DoorGuard {
public:
    using Transport = typename Door::Transport;
    /// Called on the thread of a way in.
    using Make = std::function<std::shared_ptr<Door>(const std::shared_ptr<DoorSteps>&)>;

    DoorGuard(Make make, DoorSteps::Log log, const DoorTimes& times = {})
        : make_(std::move(make)), log_(std::move(log)), times_(times), patience_(times.patience) {}
    ~DoorGuard() {
        if (auto gone = leave("the app has finished"); gone.valid()) {
            gone.wait_for(kLongestGoodbye);
        }
    }
    DoorGuard(const DoorGuard&) = delete;
    DoorGuard& operator=(const DoorGuard&) = delete;

    /// `way_in` gets the door and returns a transport. Throws what it throws, and StillClosed
    /// when it makes no step or `stop` wants no more. One call at a time.
    template <typename WayIn>
    [[nodiscard]] Transport open(const std::stop_token& stop, WayIn way_in) {
        const auto room = current_room();
        const auto attempt = std::make_shared<Attempt>();
        const auto began = Clock::now();
        auto known = room->steps()->last().number;
        std::thread{&DoorGuard::run<WayIn>, room, attempt, make_, std::move(way_in)}.detach();

        auto looked_at = began;
        auto step_at = began;
        auto deadline = began + patience_;
        while (!attempt->is_done_within(kBetweenLooks)) {
            const auto now = Clock::now();
            if (const auto number = room->steps()->last().number; number != known) {
                known = number;
                step_at = now;
                deadline = now + patience_;
            }
            if (now - std::exchange(looked_at, now) >= times_.standstill) {
                deadline = now + times_.after_standstill;
            }
            if (stop.stop_requested()) {
                leave("the player left");
                throw StillClosed("the player left");
            }
            if (now >= deadline) {
                if (step_at - began > kSlowStep) {
                    patience_ = std::min(patience_ * 3 / 2, times_.most_patience);
                }
                leave(reason(*room, now - step_at));
                throw StillClosed("the way in got stuck");
            }
        }
        room->steps()->hush(is_away(attempt->problem));
        return take(*attempt);
    }

    /// Before the system stops the app. Returns after `patience` at the latest.
    void sleep(std::chrono::milliseconds patience) {
        auto room = known_room();
        auto door = room ? room->door() : nullptr;
        if (!door) {
            return;
        }
        std::promise<void> promise;
        const auto is_asleep = promise.get_future();
        std::thread{[](auto held_room, auto held_door, std::promise<void> done) {
                        held_door->sleep();
                        held_door.reset();
                        held_room.reset();
                        done.set_value();
                    },
                    std::move(room), std::move(door), std::move(promise)}
            .detach();
        if (is_asleep.wait_for(patience) != std::future_status::ready) {
            leave("it does not go to sleep");
        }
    }

private:
    using Clock = std::chrono::steady_clock;
    using Room = DoorRoom<Door>;

    static constexpr std::chrono::milliseconds kBetweenLooks{50};
    static constexpr std::chrono::seconds kLongestGoodbye{2};
    /// Steps that come so late came over a slow network.
    static constexpr std::chrono::seconds kSlowStep{2};
    static constexpr int kMostFailures = 2;

    struct Attempt {
        [[nodiscard]] bool is_done_within(std::chrono::milliseconds time) {
            std::unique_lock lock{mutex};
            return changed.wait_for(lock, time, [this] { return is_done; });
        }

        std::mutex mutex;
        std::condition_variable changed;
        bool is_done = false;
        std::optional<Transport> transport;
        std::exception_ptr problem;
    };

    template <typename WayIn>
    static void run(std::shared_ptr<Room> room, std::shared_ptr<Attempt> attempt, Make make,
                    WayIn way_in) {
        std::optional<Transport> transport;
        std::exception_ptr problem;
        try {
            auto door = room->door();
            if (!door) {
                door = make(room->steps());
                room->put(door);
            }
            transport.emplace(way_in(*door));
        } catch (...) {
            problem = std::current_exception();
        }
        const std::scoped_lock lock{attempt->mutex};
        if (transport) {
            attempt->transport.emplace(*std::move(transport));
        }
        attempt->problem = problem;
        attempt->is_done = true;
        attempt->changed.notify_all();
    }

    Transport take(Attempt& attempt) {
        if (!attempt.problem) {
            failures_ = 0;
            patience_ = times_.patience;
            return *std::move(attempt.transport);
        }
        try {
            std::rethrow_exception(attempt.problem);
        } catch (const WorldBusy&) {
            throw;
        } catch (const NetworkAway&) {
            throw;
        } catch (const std::exception& error) {
            if (++failures_ >= kMostFailures) {
                leave(std::string{"failed again: "} + error.what());
            }
            throw;
        }
    }

    static bool is_away(const std::exception_ptr& problem) {
        try {
            if (problem) {
                std::rethrow_exception(problem);
            }
        } catch (const NetworkAway&) {
            return true;
        } catch (const std::exception&) {
        }
        return false;
    }

    static std::string reason(const Room& room, Clock::duration silence) {
        const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(silence).count();
        const auto step = room.steps()->last().step;
        return "nothing for " + std::to_string(seconds) + " s after \"" + step + '"';
    }

    std::shared_ptr<Room> known_room() {
        const std::scoped_lock lock{mutex_};
        return room_;
    }
    std::shared_ptr<Room> current_room() {
        const std::scoped_lock lock{mutex_};
        if (!room_) {
            room_ = std::make_shared<Room>(log_);
        }
        return room_;
    }
    /// The future is ready when nothing of the door is left.
    std::future<void> leave(const std::string& why) {
        failures_ = 0;
        std::shared_ptr<Room> room;
        {
            const std::scoped_lock lock{mutex_};
            room = std::exchange(room_, nullptr);
        }
        if (!room) {
            return {};
        }
        log_("The next way in starts afresh: " + why);
        std::promise<void> promise;
        auto gone = promise.get_future();
        Room::abandon(std::move(room),
                      [promise = std::move(promise)]() mutable { promise.set_value(); });
        return gone;
    }

    Make make_;
    DoorSteps::Log log_;
    DoorTimes times_;
    std::chrono::milliseconds patience_;
    /// Of sleep() and leave() on different threads.
    std::atomic<int> failures_ = 0;
    /// Held for a moment only, never during a call of a door.
    std::mutex mutex_;
    std::shared_ptr<Room> room_;
};

}  // namespace vw::client
