#pragma once

#include <VWClientCore/Net/DoorSteps.hpp>

#include <chrono>
#include <exception>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

namespace vw::client {

/// A door and all that belongs to it, which can be left behind together. Shared by the
/// threads that work on it, and gone when the last of them lets go.
template <typename Door>
class DoorRoom {
public:
    explicit DoorRoom(DoorSteps::Log log)
        : steps_(std::make_shared<DoorSteps>(std::move(log))) {}

    [[nodiscard]] const std::shared_ptr<DoorSteps>& steps() const { return steps_; }

    /// Null until there is one.
    [[nodiscard]] std::shared_ptr<Door> door() const {
        const std::scoped_lock lock{mutex_};
        return door_;
    }
    void put(std::shared_ptr<Door> door) {
        const std::scoped_lock lock{mutex_};
        door_ = std::move(door);
    }

    /// Returns at once, also when a call of the door never does. Its sockets are closed over
    /// and over, as two doors with the same key would take the answers from each other.
    /// `on_gone` is called when nothing is left.
    template <typename OnGone>
    static void abandon(std::shared_ptr<DoorRoom> room, OnGone on_gone) {
        room->steps_->give_up();
        std::thread{[room = std::move(room), on_gone = std::move(on_gone)]() mutable {
            while (true) {
                close(*room);
                if (room.use_count() == 1) {
                    break;
                }
                std::this_thread::sleep_for(kBetweenLooks);
            }
            room.reset();
            on_gone();
        }}.detach();
    }

private:
    static constexpr std::chrono::milliseconds kBetweenLooks{200};

    static void close(const DoorRoom& room) {
        try {
            if (const auto door = room.door()) {
                door->sleep();
            }
        } catch (const std::exception&) {  // Nobody is left who could do something about it.
        }
    }

    std::shared_ptr<DoorSteps> steps_;
    mutable std::mutex mutex_;
    std::shared_ptr<Door> door_;
};

}  // namespace vw::client
