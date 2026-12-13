#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Things/Thing.hpp>
#include <VWShared/Things/ThingSquare.hpp>

#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace vw::packets {

/// The things in one square of a city near the player: all of them in one or several parts
/// when the player comes near, and afterwards what changed. The server sends one that starts
/// over without things when the player has gone away.
class VWThingsPacket : public IVWTcpPacket<VWThingsPacket> {
public:
    static constexpr PacketId kId = PacketId::Things;
    /// Those that are gone count too.
    static constexpr std::size_t kMostThings = 500;
    /// So that the longest names still fit beside the most things.
    static constexpr std::size_t kMostOwners = 200;

    struct News {
        [[nodiscard]] bool operator==(const News&) const = default;

        things::ThingSquare square;
        /// Forget what was there before.
        bool starts_over = false;
        std::vector<things::Thing> things{};
        std::vector<ThingId> gone{};
        /// What the owners of `things` are called. Some can be missing.
        std::map<PersonId, std::string> owners{};
    };

    explicit VWThingsPacket(News news) : news_(std::move(news)) {}

    [[nodiscard]] const News& news() const { return news_; }

private:
    friend class IVWPacket<VWThingsPacket>;

    [[nodiscard]] static std::optional<VWThingsPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    News news_;
};

}  // namespace vw::packets
