#pragma once

#include <VWBot/Crowd/MadePictures.hpp>
#include <VWShared/Net/WrappedTransport.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>

#include <cstddef>
#include <cstring>
#include <utility>

namespace vw::bot {

/// A client's transport that notes which pictures of the world came over it.
template <typename Inner>
class PictureLog : public net::WrappedTransport<PictureLog<Inner>, Inner> {
public:
    PictureLog(Inner inner, MadePictures& made) : Base(std::move(inner)), made_(made) {}

private:
    using Base = net::WrappedTransport<PictureLog, Inner>;
    friend Base;
    friend class net::ITransport<PictureLog>;

    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        auto noting = [&](PeerId from, packets::Channel channel, ByteView frame) {
            note(channel, frame);
            handler(from, channel, frame);
        };
        return Base::do_poll(noting);
    }

    void note(packets::Channel channel, ByteView frame) {
        using packets::VWAvatarsPacket;
        wire::AvatarsHeader header;
        if (channel == VWAvatarsPacket::kChannel && frame.size() > sizeof(header) &&
            static_cast<packets::PacketId>(frame.front()) == VWAvatarsPacket::kId) {
            std::memcpy(&header, frame.data() + 1, sizeof(header));
            made_.note(header.server_tick());
        }
    }

    MadePictures& made_;
};

}  // namespace vw::bot
