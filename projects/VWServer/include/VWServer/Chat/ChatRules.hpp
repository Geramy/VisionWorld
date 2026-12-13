#pragma once

#include <chrono>
#include <cstddef>

namespace vw::server {

struct ChatRules {
    /// How far away a message for those nearby is read.
    float nearby_metres = 25.0F;

    /// How many messages someone may write in a row, and after that one in so long.
    std::size_t messages_in_a_row = 5;
    std::chrono::milliseconds time_per_message{2'000};
    /// The same over a longer time, so nobody fills the place for hours.
    std::size_t messages_for_a_while = 40;
    std::chrono::milliseconds time_per_message_for_a_while{6'000};

    /// How many copies of messages leave the server in one step of the world, whatever
    /// people write. The rest waits for the next.
    std::size_t copies_per_step = 600;
    /// When more than this wait, nobody can write to those nearby.
    std::size_t most_waiting_copies = 60'000;

    /// How long a message waits for someone who is away.
    std::chrono::hours longest_wait{30 * 24};
    /// In a larger group only those who are in the world get a message.
    std::size_t largest_group_with_mail = 500;

    /// The same limits for reports.
    std::size_t reports_in_a_row = 5;
    std::chrono::minutes time_per_report{10};
    /// How often the server looks for what was decided about people.
    std::chrono::milliseconds time_between_orders{5'000};
};

}  // namespace vw::server
