#pragma once

#include <VWClientCore/Things/KnownThings.hpp>

#include <cstddef>
#include <cstdint>

namespace vw::bot {

/// How long it takes until somebody who comes knows what is built around them.
class ThingArrival {
public:
    /// After each step: what the bot knows by now, how long it is there and what it has received.
    void note(const client::KnownThings& known, double seconds_in_world, std::uint64_t received_bytes) {
        if (known.change_count() == changes_) {
            return;
        }
        changes_ = known.change_count();
        things_ = 0;
        for (const auto& [square, things] : known.squares()) {
            things_ += things->size();
        }
        if (things_ > most_) {
            most_ = things_;
            seconds_ = seconds_in_world;
            bytes_ = received_bytes;
        }
    }

    /// The most at once.
    [[nodiscard]] std::size_t most() const { return most_; }
    /// When they were there, after joining.
    [[nodiscard]] double seconds() const { return seconds_; }
    /// All that had come by then, also land and people.
    [[nodiscard]] std::uint64_t bytes() const { return bytes_; }

private:
    std::uint64_t changes_ = 0;
    std::size_t things_ = 0;
    std::size_t most_ = 0;
    double seconds_ = 0.0;
    std::uint64_t bytes_ = 0;
};

}  // namespace vw::bot
