#include "GlbData.hpp"

#include "GlbNumbers.hpp"

#include <flatbuffers/idl.h>

#include <bit>
#include <cstring>
#include <string>
#include <string_view>

namespace vw::scan {
namespace {

static_assert(std::endian::native == std::endian::little, ".glb files are little endian");

constexpr std::uint32_t kVersion = 2;
constexpr std::uint32_t kJson = 0x4E4F534A;
constexpr std::uint32_t kBinary = 0x004E4942;

std::uint32_t word_at(ByteView bytes, std::size_t at) {
    std::uint32_t word = 0;
    std::memcpy(&word, bytes.data() + at, sizeof word);
    return word;
}

ByteView take_part(ByteView& rest, std::uint32_t kind) {
    const ByteView head = GlbData::take(rest, 8);
    if (word_at(head, 4) != kind) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    return GlbData::take(rest, word_at(head, 0));
}

bool is_packed(std::string_view extension) {
    return extension == "KHR_draco_mesh_compression" || extension.ends_with("meshopt_compression");
}

/// Those that only change how a surface looks may be left out.
bool can_be_read(std::string_view extension) {
    return extension.starts_with("KHR_materials_") || extension == "KHR_mesh_quantization" ||
           extension == "KHR_texture_transform" || extension == "KHR_texture_basisu" ||
           extension == "EXT_texture_webp";
}

}  // namespace

ByteView GlbData::take(ByteView& rest, std::size_t length) {
    if (length > rest.size()) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    const ByteView taken = rest.first(length);
    rest = rest.subspan(length);
    return taken;
}

GlbData::GlbData(ByteView file, const ModelLimits& limits) : limits_(limits) {
    if (file.size() < 12 || word_at(file, 4) != kVersion) {
        throw ModelStop{ModelTrouble::kNotSupported};
    }
    ByteView rest = file.subspan(12);
    const ByteView text_part = take_part(rest, kJson);
    if (text_part.size() > limits.text_bytes) {
        throw ModelStop{ModelTrouble::kFileTooLarge};
    }
    if (!rest.empty()) {
        binary_ = take_part(rest, kBinary);
    }

    const std::string text(reinterpret_cast<const char*>(text_part.data()), text_part.size());
    flatbuffers::Parser parser;
    flexbuffers::Builder builder;
    if (!parser.ParseFlexBuffer(text.c_str(), nullptr, &builder)) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    tree_ = builder.GetBuffer();
    const flexbuffers::Reference root = flexbuffers::GetRoot(tree_);
    if (!root.IsMap()) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    root_ = root.AsMap();
    check_extensions();
    if (count("buffers") > 1 || (count("buffers") == 1 && !entry("buffers", 0)["uri"].IsNull())) {
        throw ModelStop{ModelTrouble::kNeedsOtherFiles};
    }
}

void GlbData::check_extensions() const {
    constexpr const char* kList = "extensionsRequired";
    const std::size_t needed = count(kList);
    for (std::size_t i = 0; i < needed; ++i) {
        const auto name = root_[kList].AsVector()[i].AsString();
        if (const std::string_view extension{name.c_str(), name.length()}; !can_be_read(extension)) {
            throw ModelStop{is_packed(extension) ? ModelTrouble::kPacked : ModelTrouble::kNotSupported};
        }
    }
}

std::size_t GlbData::count(const char* list) const {
    const flexbuffers::Reference found = root_[list];
    if (!found.IsNull() && !found.IsUntypedVector()) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    return found.AsVector().size();
}

flexbuffers::Map GlbData::entry(const char* list, std::size_t number) const {
    if (number >= count(list)) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    const flexbuffers::Reference found = root_[list].AsVector()[number];
    if (!found.IsMap()) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    return found.AsMap();
}

ByteView GlbData::view(std::size_t number) const {
    const flexbuffers::Map found = entry("bufferViews", number);
    if (GlbNumbers::needed(found["buffer"]) != 0) {
        throw ModelStop{ModelTrouble::kDamaged};
    }
    ByteView rest = binary_;
    take(rest, GlbNumbers::whole(found["byteOffset"]).value_or(0));
    return take(rest, GlbNumbers::needed(found["byteLength"]));
}

}  // namespace vw::scan
