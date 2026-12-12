#pragma once

#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/Tile.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// A player wants to know what they may do with a piece of land. A VWLandFactsPacket
/// answers, unless they ask too often.
class VWLandQuestionPacket : public IVWTcpPacket<VWLandQuestionPacket> {
public:
    static constexpr PacketId kId = PacketId::LandQuestion;

    VWLandQuestionPacket(std::uint32_t request, const land::CityPlace& city,
                         const land::Tile& tile)
        : request_(request), city_(city), tile_(tile) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const land::CityPlace& city() const { return city_; }
    [[nodiscard]] const land::Tile& tile() const { return tile_; }

private:
    friend class IVWPacket<VWLandQuestionPacket>;

    [[nodiscard]] static std::optional<VWLandQuestionPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    land::CityPlace city_;
    land::Tile tile_;
};

}  // namespace vw::packets
