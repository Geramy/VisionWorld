#pragma once

#include <VWShared/Chat/Report.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <utility>

namespace vw::packets {

/// A player reports what someone wrote. The server answers with a VWChatAnswerPacket.
class VWChatReportPacket : public IVWTcpPacket<VWChatReportPacket> {
public:
    static constexpr PacketId kId = PacketId::ChatReport;

    /// With more than Report::kMostMessages, or for a reason that is not known, it is not read.
    VWChatReportPacket(std::uint32_t request, chat::Report report)
        : request_(request), report_(std::move(report)) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const chat::Report& report() const { return report_; }

private:
    friend class IVWPacket<VWChatReportPacket>;

    [[nodiscard]] static std::optional<VWChatReportPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    chat::Report report_;
};

}  // namespace vw::packets
