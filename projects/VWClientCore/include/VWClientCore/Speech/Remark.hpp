#pragma once

#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <string>

namespace vw::client {

/// What somebody nearby has just said. Nothing from people the player does not want to hear.
struct Remark {
    PlayerId speaker{};
    std::string text;
    TimePoint heard_at;
};

/// From the network thread to the drawing thread. One that is dropped, because nobody draws,
/// is still in the chat.
using RemarkBox = Mailbox<Remark, 64>;

}  // namespace vw::client
