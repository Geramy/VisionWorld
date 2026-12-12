#include <VWShared/Packets/Chat/AudienceWire.hpp>

namespace vw::packets {
namespace {

struct Writer {
    AudienceWire::Written operator()(const chat::Nearby&) const {
        return {wire::ChatAudience::ChatNearby, wire::CreateChatNearby(builder).Union()};
    }
    AudienceWire::Written operator()(PersonId person) const {
        const auto id = static_cast<std::uint64_t>(person);
        return {wire::ChatAudience::ChatFriend, wire::CreateChatFriend(builder, id).Union()};
    }
    AudienceWire::Written operator()(GroupId group) const {
        const auto id = static_cast<std::uint64_t>(group);
        return {wire::ChatAudience::ChatGroup, wire::CreateChatGroup(builder, id).Union()};
    }

    flatbuffers::FlatBufferBuilder& builder;
};

}  // namespace

AudienceWire::Written AudienceWire::write(flatbuffers::FlatBufferBuilder& builder,
                                          const chat::Audience& audience) {
    return std::visit(Writer{builder}, audience);
}

}  // namespace vw::packets
