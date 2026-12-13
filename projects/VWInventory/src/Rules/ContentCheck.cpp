#include <VWInventory/Rules/ContentCheck.hpp>

#include <VWSchemas/inventory/PlaceMark_generated.h>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Inventory/SmallContent.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Objects/ModelWire.hpp>
#include <VWShared/Text/PlainText.hpp>

#include <cmath>
#include <string_view>

namespace vw::inventory {
namespace {

bool is_note(ByteView content) {
    const std::string_view text{reinterpret_cast<const char*>(content.data()), content.size()};
    return PlainText::from(text, PlainText::Lines::Many) == text;
}

bool is_place(ByteView content) {
    const auto mark = packets::StructPayload<wire::PlaceMark>::read_exact(content);
    return mark && is_valid(mark->position()) && std::isfinite(mark->yaw());
}

}  // namespace

bool ContentCheck::is_good(EntryKind kind, ByteView content) {
    if (content.size() > SmallContent::kMaxBytes) {
        return false;
    }
    switch (kind) {
        case EntryKind::Note:
            return is_note(content);
        case EntryKind::Place:
            return is_place(content);
        case EntryKind::Thing:
            return packets::ModelWire::read_bytes(content).has_value();
        default:
            return false;
    }
}

}  // namespace vw::inventory
