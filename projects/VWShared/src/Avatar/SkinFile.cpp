#include <VWShared/Avatar/SkinFile.hpp>

#include <VWSchemas/looks/SkinFile_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <algorithm>

namespace vw::avatar {
namespace {

constexpr Sha256::Digest kNone{};

using Bytes = flatbuffers::Vector<std::uint8_t>;

std::optional<Sha256::Digest> name_in(const Bytes* bytes) {
    Sha256::Digest name;
    if (bytes == nullptr || bytes->size() != name.size()) {
        return std::nullopt;
    }
    std::ranges::copy(*bytes, name.begin());
    return name;
}

}  // namespace

std::vector<Sha256::Digest> SkinFile::pages() const {
    std::vector pages{face, head, body};
    for (const auto& fine : {fine_face, fine_body}) {
        if (fine) {
            pages.push_back(*fine);
        }
    }
    return pages;
}

ByteBuffer SkinFile::to_bytes() const {
    flatbuffers::FlatBufferBuilder builder;
    const auto write = [&](const Sha256::Digest& name) { return builder.CreateVector(name.data(), name.size()); };
    // One after the other, so that the same skin always gives the same bytes.
    const auto usual_face = write(face);
    const auto usual_head = write(head);
    const auto usual_body = write(body);
    const auto finer_face = write(fine_face.value_or(kNone));
    const auto finer_body = write(fine_body.value_or(kNone));
    const auto root =
        wire::CreateSkinFile(builder, usual_face, usual_head, usual_body, finer_face, finer_body, layout);
    ByteBuffer bytes;
    packets::TablePayload<wire::SkinFile>::append(builder, root, bytes);
    return bytes;
}

std::optional<SkinFile> SkinFile::from_bytes(ByteView bytes) {
    const auto file = packets::TablePayload<wire::SkinFile>::parse(bytes);
    if (!file) {
        return std::nullopt;
    }
    const auto& table = file->table();
    const auto face = name_in(table.face());
    const auto head = name_in(table.head());
    const auto body = name_in(table.body());
    const auto fine_face = name_in(table.fine_face());
    const auto fine_body = name_in(table.fine_body());
    if (!face || !head || !body || !fine_face || !fine_body || (*fine_face == kNone) != (*fine_body == kNone)) {
        return std::nullopt;
    }
    SkinFile skin{.face = *face, .head = *head, .body = *body, .fine_face = {}, .fine_body = {},
                  .layout = table.layout()};
    if (*fine_face != kNone) {
        skin.fine_face = fine_face;
        skin.fine_body = fine_body;
    }
    return skin;
}

}  // namespace vw::avatar
