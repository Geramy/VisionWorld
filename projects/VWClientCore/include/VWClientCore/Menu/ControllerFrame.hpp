#pragma once

namespace vw::client {

/// UI commands can open and close a toolbar within one frame. Any UI ownership
/// during that frame keeps the same stick and A input out of player motion. The
/// action can also claim the frame when a command starts targeting but hits nothing.
template <typename Inbox, typename OwnsInput, typename Act>
[[nodiscard]] bool controller_took_frame(Inbox& inbox, OwnsInput owns_input, Act act) {
    bool took_frame = owns_input();
    while (const auto command = inbox.take()) {
        const bool used = act(*command);
        took_frame = used || owns_input() || took_frame;
    }
    return took_frame;
}

}  // namespace vw::client
