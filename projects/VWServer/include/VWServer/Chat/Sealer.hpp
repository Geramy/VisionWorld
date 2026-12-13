#pragma once

#include <VWServer/Chat/KeyedHash.hpp>
#include <VWShared/Chat/Message.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <optional>

namespace vw::server {

/// Seals the messages that leave the server, so that a report can prove later what was
/// written. The keys are in memory only and change: a seal can be checked for one to two
/// days, and not after the server has started again.
class Sealer {
public:
    static constexpr std::chrono::hours kKeyLife{24};

    /// For this reader, so that nobody can report what others got.
    void seal(chat::Message& message, PersonId reader, TimePoint now);

    /// Whether this server sent just this message to the reader, not too long ago.
    [[nodiscard]] bool is_genuine(const chat::Message& message, PersonId reader, TimePoint now);

private:
    void renew(TimePoint now);

    KeyedHash::Key key_ = KeyedHash::Key::random();
    KeyedHash::Key key_before_ = KeyedHash::Key::random();
    std::optional<TimePoint> made_at_;
};

}  // namespace vw::server
