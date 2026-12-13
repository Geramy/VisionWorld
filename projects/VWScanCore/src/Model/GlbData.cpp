#include "GlbData.hpp"

#include <VWScanCore/Model/PictureSize.hpp>

#include <flatbuffers/idl.h>

#include <algorithm>
#include <bit>
#include <cstring>
#include <string>

namespace vw::scan {
namespace {

static_assert(std::endian::native == std::endian::little, ".glb files are little endian");

constexpr std::uint32_t kMagic = 0x46546C67;
constexpr std::uint32_t kJson = 0x4E4F534A;
constexpr std::uint32_t kBinary = 0x004E4942;
constexpr std::size_t kMostText = 1U << 20U;
constexpr std::size_t kLargestStride = 252;

constexpr std::size_t kByte = 5121;
constexpr std::size_t kShort = 5123;
constexpr std::size_t kInt = 5125;
constexpr std::size_t kFloat = 5126;

template <typename Value>
Value value_at(ByteView bytes, std::size_t at) {
    Value value{};
    std::memcpy(&value, bytes.data() + at, sizeof value);
    return value;
}

std::size_t size_of(std::size_t kind) {
    switch (kind) {
        case kByte: return 1;
        case kShort: return 2;
        case kInt:
        case kFloat: return 4;
        default: throw GlbStop{GlbTrouble::kNotSupported};
    }
}

float float_at(ByteView bytes, std::size_t at, std::size_t kind) {
    switch (kind) {
        case kFloat: return value_at<float>(bytes, at);
        case kShort: return static_cast<float>(value_at<std::uint16_t>(bytes, at)) / 65535.0F;
        case kByte: return static_cast<float>(value_at<std::uint8_t>(bytes, at)) / 255.0F;
        default: throw GlbStop{GlbTrouble::kNotSupported};
    }
}

/// Cuts `length` bytes from the front and refuses when there are fewer.
ByteView take(ByteView& rest, std::size_t length) {
    if (length > rest.size()) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    const ByteView taken = rest.first(length);
    rest = rest.subspan(length);
    return taken;
}

ByteView take_part(ByteView& rest, std::uint32_t kind) {
    const ByteView head = take(rest, 8);
    if (value_at<std::uint32_t>(head, 4) != kind) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    return take(rest, value_at<std::uint32_t>(head, 0));
}

}  // namespace

std::optional<std::size_t> whole_number(flexbuffers::Reference value) {
    if (value.IsNull()) {
        return std::nullopt;
    }
    if (value.IsUInt()) {
        return static_cast<std::size_t>(value.AsUInt64());
    }
    if (!value.IsInt() || value.AsInt64() < 0) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    return static_cast<std::size_t>(value.AsInt64());
}

std::size_t needed_number(flexbuffers::Reference value) {
    const auto number = whole_number(value);
    return number ? *number : throw GlbStop{GlbTrouble::kDamaged};
}

GlbData::GlbData(ByteView file, const GlbLimits& limits) : limits_(limits) {
    if (file.size() < 12 || value_at<std::uint32_t>(file, 0) != kMagic ||
        value_at<std::uint32_t>(file, 4) != 2) {
        throw GlbStop{GlbTrouble::kNotGlb};
    }
    if (file.size() > limits.file_bytes) {
        throw GlbStop{GlbTrouble::kFileTooLarge};
    }
    ByteView rest = file.subspan(12);
    const ByteView text_part = take_part(rest, kJson);
    if (text_part.size() > kMostText) {
        throw GlbStop{GlbTrouble::kFileTooLarge};
    }
    if (!rest.empty()) {
        binary_ = take_part(rest, kBinary);
    }

    const std::string text(reinterpret_cast<const char*>(text_part.data()), text_part.size());
    flatbuffers::Parser parser;
    flexbuffers::Builder builder;
    if (!parser.ParseFlexBuffer(text.c_str(), nullptr, &builder)) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    tree_ = builder.GetBuffer();
    const flexbuffers::Reference root = flexbuffers::GetRoot(tree_);
    if (!root.IsMap()) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    root_ = root.AsMap();
    if (count("extensionsRequired") > 0) {
        throw GlbStop{GlbTrouble::kNotSupported};
    }
    if (count("buffers") > 1 || (count("buffers") == 1 && !entry("buffers", 0)["uri"].IsNull())) {
        throw GlbStop{GlbTrouble::kNeedsOtherFiles};
    }
}

std::size_t GlbData::count(const char* list) const {
    const flexbuffers::Reference found = root_[list];
    if (!found.IsNull() && !found.IsUntypedVector()) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    return found.AsVector().size();
}

flexbuffers::Map GlbData::entry(const char* list, std::size_t number) const {
    if (number >= count(list)) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    const flexbuffers::Reference found = root_[list].AsVector()[number];
    if (!found.IsMap()) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    return found.AsMap();
}

ByteView GlbData::view(std::size_t number) const {
    const flexbuffers::Map found = entry("bufferViews", number);
    if (needed_number(found["buffer"]) != 0) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    ByteView rest = binary_;
    take(rest, whole_number(found["byteOffset"]).value_or(0));
    return take(rest, needed_number(found["byteLength"]));
}

GlbData::Values GlbData::values(std::size_t accessor, std::string_view type, std::size_t parts) const {
    const flexbuffers::Map found = entry("accessors", accessor);
    if (!found["sparse"].IsNull() || found["bufferView"].IsNull()) {
        throw GlbStop{GlbTrouble::kNotSupported};
    }
    if (found["type"].AsString().str() != type) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    Values values;
    values.count = needed_number(found["count"]);
    if (values.count > limits_.triangles * 3) {
        throw GlbStop{GlbTrouble::kTooManyTriangles};
    }
    values.kind = needed_number(found["componentType"]);
    const std::size_t size = size_of(values.kind) * parts;
    const std::size_t view_number = needed_number(found["bufferView"]);
    values.stride = whole_number(entry("bufferViews", view_number)["byteStride"]).value_or(size);
    values.bytes = view(view_number);
    take(values.bytes, whole_number(found["byteOffset"]).value_or(0));
    if (values.stride < size || values.stride > kLargestStride || values.count == 0 ||
        (values.count - 1) * values.stride + size > values.bytes.size()) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    return values;
}

template <std::size_t Parts>
std::vector<std::array<float, Parts>> GlbData::floats(std::size_t accessor, std::string_view type) const {
    const Values from = values(accessor, type, Parts);
    std::vector<std::array<float, Parts>> all(from.count);
    for (std::size_t i = 0; i < all.size(); ++i) {
        for (std::size_t part = 0; part < Parts; ++part) {
            all[i][part] = float_at(from.bytes, i * from.stride + part * size_of(from.kind), from.kind);
        }
    }
    return all;
}

std::vector<std::array<float, 3>> GlbData::triples(std::size_t accessor) const {
    return floats<3>(accessor, "VEC3");
}

std::vector<std::array<float, 2>> GlbData::pairs(std::size_t accessor) const {
    return floats<2>(accessor, "VEC2");
}

std::vector<std::uint32_t> GlbData::corners(std::size_t accessor) const {
    const Values from = values(accessor, "SCALAR", 1);
    std::vector<std::uint32_t> all(from.count);
    for (std::size_t i = 0; i < all.size(); ++i) {
        const std::size_t at = i * from.stride;
        switch (from.kind) {
            case kByte: all[i] = value_at<std::uint8_t>(from.bytes, at); break;
            case kShort: all[i] = value_at<std::uint16_t>(from.bytes, at); break;
            case kInt: all[i] = value_at<std::uint32_t>(from.bytes, at); break;
            default: throw GlbStop{GlbTrouble::kDamaged};
        }
    }
    return all;
}

ByteBuffer GlbData::picture(flexbuffers::Reference texture) const {
    if (texture.IsNull()) {
        return {};
    }
    const auto source = whole_number(entry("textures", needed_number(texture.AsMap()["index"]))["source"]);
    if (!source) {
        throw GlbStop{GlbTrouble::kNotSupported};
    }
    const flexbuffers::Map image = entry("images", *source);
    if (!image["uri"].IsNull()) {
        throw GlbStop{GlbTrouble::kNeedsOtherFiles};
    }
    const ByteView file = view(needed_number(image["bufferView"]));
    const auto size = picture_size(file);
    if (!size) {
        throw GlbStop{GlbTrouble::kNotSupported};
    }
    if (std::max(size->width, size->height) > limits_.picture_side) {
        throw GlbStop{GlbTrouble::kPictureTooLarge};
    }
    return {file.begin(), file.end()};
}

}  // namespace vw::scan
