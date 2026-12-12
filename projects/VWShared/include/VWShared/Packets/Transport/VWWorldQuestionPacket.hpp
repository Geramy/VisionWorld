#pragma once

#include <VWShared/Core/WorldProof.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

namespace vw::packets {

/// The first thing an app sends in the Nexus network: it asks whether the other side
/// runs the world. It says nothing about the player before the answer is good.
class VWWorldQuestionPacket : public IVWTcpPacket<VWWorldQuestionPacket> {
public:
    static constexpr PacketId kId = PacketId::WorldQuestion;

    explicit VWWorldQuestionPacket(const WorldQuestion& question) : question_(question) {}

    [[nodiscard]] const WorldQuestion& question() const { return question_; }

private:
    friend class IVWPacket<VWWorldQuestionPacket>;

    [[nodiscard]] static std::optional<VWWorldQuestionPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    WorldQuestion question_;
};

}  // namespace vw::packets
