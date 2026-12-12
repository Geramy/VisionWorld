#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/Channel.hpp>

namespace vw::net {

/// A frame waiting to be handled.
struct Message {
    PeerId from;
    packets::Channel channel;
    ByteBuffer frame;
};

}  // namespace vw::net
