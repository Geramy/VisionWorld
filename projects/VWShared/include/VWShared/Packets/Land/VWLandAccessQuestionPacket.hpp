#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// A player wants to know who may do what on a piece of land. A VWLandAccessPacket
/// answers, unless they ask too often.
class VWLandAccessQuestionPacket : public IVWTcpPacket<VWLandAccessQuestionPacket> {
public:
    static constexpr PacketId kId = PacketId::LandAccessQuestion;

    VWLandAccessQuestionPacket(std::uint32_t request, AreaId area)
        : request_(request), area_(area) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] AreaId area() const { return area_; }

private:
    friend class IVWPacket<VWLandAccessQuestionPacket>;

    [[nodiscard]] static std::optional<VWLandAccessQuestionPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    AreaId area_;
};

}  // namespace vw::packets
