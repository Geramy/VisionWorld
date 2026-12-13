#include <VWShared/Packets/Objects/VWLooseNewsPacket.hpp>

#include <VWShared/Globe/Place.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::packets {
namespace {

[[nodiscard]] bool is_valid(const wire::LooseThing& thing) {
    const auto size = thing.turn_x() * thing.turn_x() + thing.turn_y() * thing.turn_y() +
                      thing.turn_z() * thing.turn_z() + thing.turn_w() * thing.turn_w();
    // What is not a number makes the sum none either.
    const auto motion = thing.speed_x() + thing.speed_y() + thing.speed_z() + thing.spin_x() +
                        thing.spin_y() + thing.spin_z();
    return thing.thing() != 0 && size > 0.9F && size < 1.1F && std::isfinite(motion) &&
           globe::Place{thing.x(), thing.y(), thing.z()}.is_valid();
}

[[nodiscard]] bool is_valid(const wire::LooseHolder& holder) {
    return holder.thing() != 0 && holder.hand() <= 1;
}

template <typename Row>
[[nodiscard]] bool read(const flatbuffers::Vector<const Row*>& rows, std::size_t most,
                        std::vector<Row>& out) {
    if (rows.size() > most || !are_aligned(&rows)) {
        return false;
    }
    for (const auto* row : rows) {
        if (!is_valid(*row)) {
            return false;
        }
        out.push_back(*row);
    }
    return true;
}

template <typename Row>
void shorten(std::vector<Row>& rows, std::size_t most) {
    if (rows.size() > most) {
        rows.resize(most);
    }
}

}  // namespace

VWLooseNewsPacket::VWLooseNewsPacket(News news) : news_(std::move(news)) {
    shorten(news_.things, kMaxThings);
    shorten(news_.holders, kMaxHolders);
    shorten(news_.gone, kMaxGone);
}

std::optional<VWLooseNewsPacket> VWLooseNewsPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::LooseNews>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& table = parsed->table();
    News news{.server_tick = table.server_tick(), .things = {}, .holders = {}, .gone = {}};
    if (!read(*table.things(), kMaxThings, news.things) ||
        !read(*table.holders(), kMaxHolders, news.holders) || table.gone()->size() > kMaxGone) {
        return std::nullopt;
    }
    news.gone.assign(table.gone()->begin(), table.gone()->end());
    return VWLooseNewsPacket{std::move(news)};
}

void VWLooseNewsPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto things = builder.CreateVectorOfStructs(news_.things);
    const auto holders = builder.CreateVectorOfStructs(news_.holders);
    const auto gone = builder.CreateVector(news_.gone);
    TablePayload<wire::LooseNews>::append(
        builder, wire::CreateLooseNews(builder, news_.server_tick, things, holders, gone), out);
}

}  // namespace vw::packets
