#pragma once

#include <VWSchemas/objects/LooseNews_generated.h>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::packets {

/// What a player has to know for certain about the loose things around them: new ones and
/// those that came to rest, exactly, who holds what, and what is gone.
class VWLooseNewsPacket : public IVWTcpPacket<VWLooseNewsPacket> {
public:
    static constexpr PacketId kId = PacketId::LooseNews;
    static constexpr std::size_t kMaxThings = 256;
    static constexpr std::size_t kMaxHolders = 256;
    static constexpr std::size_t kMaxGone = 4096;

    struct News {
        std::uint32_t server_tick = 0;
        std::vector<wire::LooseThing> things;
        std::vector<wire::LooseHolder> holders;
        std::vector<std::uint32_t> gone;

        [[nodiscard]] bool is_empty() const {
            return things.empty() && holders.empty() && gone.empty();
        }
    };

    /// More than the most of each is left out.
    explicit VWLooseNewsPacket(News news);

    [[nodiscard]] const News& news() const { return news_; }

private:
    friend class IVWPacket<VWLooseNewsPacket>;

    [[nodiscard]] static std::optional<VWLooseNewsPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    News news_;
};

}  // namespace vw::packets
