#include <VWShared/Avatar/LookWire.hpp>

#include <VWShared/Packets/Core/TablePayload.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace vw::avatar {
namespace {

constexpr float kSteps = 127.0F;
constexpr std::uint32_t kHighestColor = 0xFF'FF'FF;

/// Each at most once, in order, and none that does not exist.
template <typename Rows, typename NumberOf>
bool is_in_order(const Rows& rows, std::size_t end, NumberOf number_of) {
    std::size_t next = 0;
    for (const auto* row : rows) {
        const std::size_t number = number_of(*row);
        if (number < next || number >= end) {
            return false;
        }
        next = number + 1;
    }
    return true;
}

}  // namespace

flatbuffers::Offset<wire::Look> LookWire::write(flatbuffers::FlatBufferBuilder& builder,
                                                const AvatarLook& look) {
    std::vector<wire::SliderSetting> sliders;
    for (std::size_t i = 0; i < Skeleton::kSliders.size(); ++i) {
        const auto amount = std::lround(look.slider(Skeleton::kSliders.id_at(i)) * kSteps);
        if (amount != 0) {
            sliders.emplace_back(static_cast<std::uint8_t>(i), static_cast<std::int8_t>(amount));
        }
    }
    std::vector<wire::SlotSetting> slots;
    for (std::size_t i = 0; i < Skeleton::kSlots.size(); ++i) {
        const auto& item = look.item(Skeleton::kSlots.id_at(i));
        if (item != AvatarLook::Item{}) {
            slots.emplace_back(static_cast<std::uint8_t>(i), static_cast<std::uint32_t>(item.id), item.tint);
        }
    }
    const auto person = builder.CreateString(look.person());
    const auto slider_rows = builder.CreateVectorOfStructs(sliders);
    const auto slot_rows = builder.CreateVectorOfStructs(slots);
    const auto& skin = look.painted_skin();
    const auto painted = skin ? builder.CreateVector(skin->data(), skin->size()) : 0;
    return wire::CreateLook(builder, person, slider_rows, slot_rows, painted);
}

std::optional<AvatarLook> LookWire::read(const wire::Look& look) {
    const auto& sliders = *look.sliders();
    const auto& slots = *look.slots();
    AvatarLook found;
    if (!found.set_person(look.person()->string_view()) ||
        !is_in_order(sliders, Skeleton::kSliders.size(), [](const auto& row) { return row.slider(); }) ||
        !is_in_order(slots, Skeleton::kSlots.size(), [](const auto& row) { return row.slot(); })) {
        return std::nullopt;
    }
    for (const auto* row : sliders) {
        const auto slider = Skeleton::kSliders.id_at(row->slider());
        const auto amount = static_cast<float>(row->amount()) / kSteps;
        if (amount < Skeleton::kSliders[slider].lowest) {
            return std::nullopt;
        }
        found.set_slider(slider, amount);
    }
    for (const auto* row : slots) {
        if (row->tint() > kHighestColor) {
            return std::nullopt;
        }
        found.wear(Skeleton::kSlots.id_at(row->slot()), {LookItemId{row->item()}, row->tint()});
    }
    if (const auto* painted = look.painted_skin()) {
        Sha256::Digest name;
        if (painted->size() != name.size()) {
            return std::nullopt;
        }
        std::ranges::copy(*painted, name.begin());
        found.set_painted_skin(name);
    }
    return found;
}

ByteBuffer LookWire::to_bytes(const AvatarLook& look) {
    flatbuffers::FlatBufferBuilder builder;
    const auto root = write(builder, look);
    ByteBuffer bytes;
    packets::TablePayload<wire::Look>::append(builder, root, bytes);
    return bytes;
}

std::optional<AvatarLook> LookWire::from_bytes(ByteView bytes) {
    const auto look = packets::TablePayload<wire::Look>::parse(bytes);
    return look ? read(look->table()) : std::nullopt;
}

}  // namespace vw::avatar
