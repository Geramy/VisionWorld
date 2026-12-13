#include <VWScanCore/Model/WriteGlb.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <string_view>

namespace vw::scan {
namespace {

static_assert(std::endian::native == std::endian::little, ".glb files are little endian");

constexpr std::uint32_t kMagic = 0x46546C67;
constexpr std::uint32_t kVersion = 2;
constexpr std::uint32_t kJson = 0x4E4F534A;
constexpr std::uint32_t kBinary = 0x004E4942;
constexpr int kFloat = 5126;
constexpr int kUnsignedInt = 5125;
constexpr int kPointData = 34962;
constexpr int kCornerData = 34963;

using avatar::Vector3;

bool fits_together(const ModelLevel& level) {
    const std::size_t points = level.points.size();
    return points > 0 && level.normals.size() == points && level.picture_places.size() == points &&
           !level.corners.empty() && level.corners.size() % 3 == 0 &&
           std::ranges::all_of(level.corners, [&](std::uint32_t at) { return at < points; }) &&
           std::ranges::all_of(level.points, [](const Vector3& p) {
               return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
           });
}

std::string triple(const Vector3& v) {
    // std::to_string would round small things to nothing.
    const auto text = [](float value) {
        std::string digits(32, '\0');
        const int length = std::snprintf(digits.data(), digits.size(), "%.9g", static_cast<double>(value));
        digits.resize(static_cast<std::size_t>(length));
        return digits;
    };
    return "[" + text(v.x) + "," + text(v.y) + "," + text(v.z) + "]";
}

void append(std::string& list, std::string_view item) {
    if (!list.empty()) {
        list += ',';
    }
    list += item;
}

class GlbText {
public:
    void add(const ModelLevel& level) {
        const std::string number = std::to_string(levels_);
        const std::string name = levels_ == 0 ? "Thing" : "Thing_LOD" + number;
        Vector3 low = level.points.front();
        Vector3 high = low;
        for (const Vector3& p : level.points) {
            low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
            high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
        }
        const std::string points =
            accessor(level.points, kFloat, "VEC3", kPointData,
                     ",\"min\":" + triple(low) + ",\"max\":" + triple(high));
        const std::string normals = accessor(level.normals, kFloat, "VEC3", kPointData);
        const std::string places = accessor(level.picture_places, kFloat, "VEC2", kPointData);
        const std::string corners = accessor(level.corners, kUnsignedInt, "SCALAR", kCornerData);

        std::string surface = "\"metallicFactor\":0,\"roughnessFactor\":0.9";
        if (!level.color_picture.empty()) {
            surface += ",\"baseColorTexture\":{\"index\":" + picture(level.color_picture) + "}";
        }
        std::string material = "{\"pbrMetallicRoughness\":{" + surface + "}";
        if (!level.normal_picture.empty()) {
            material += ",\"normalTexture\":{\"index\":" + picture(level.normal_picture) + "}";
        }
        append(materials_, material + "}");
        append(meshes_, "{\"name\":\"" + name + "\",\"primitives\":[{\"attributes\":{\"POSITION\":" +
                            points + ",\"NORMAL\":" + normals + ",\"TEXCOORD_0\":" + places +
                            "},\"indices\":" + corners + ",\"material\":" + number + "}]}");
        append(nodes_, "{\"name\":\"" + name + "\",\"mesh\":" + number + "}");
        append(node_numbers_, number);
        ++levels_;
    }

    [[nodiscard]] ByteBuffer file() const {
        std::string json = "{\"asset\":{\"version\":\"2.0\",\"generator\":\"Vision World scan\"},"
                           "\"scene\":0,\"scenes\":[{\"nodes\":[" + node_numbers_ + "]}],\"nodes\":[" +
                           nodes_ + "],\"meshes\":[" + meshes_ + "],\"materials\":[" + materials_ +
                           "],\"accessors\":[" + accessors_ + "],\"bufferViews\":[" + views_ +
                           "],\"buffers\":[{\"byteLength\":" + std::to_string(binary_.size()) + "}]";
        if (!images_.empty()) {
            json += ",\"images\":[" + images_ + "],\"textures\":[" + textures_ + "]";
        }
        json += "}";
        json.resize((json.size() + 3) / 4 * 4, ' ');

        ByteBuffer file;
        const std::size_t size = 12 + 8 + json.size() + 8 + binary_.size();
        for (const std::uint32_t word : {kMagic, kVersion, static_cast<std::uint32_t>(size),
                                         static_cast<std::uint32_t>(json.size()), kJson}) {
            put(file, std::as_bytes(std::span{&word, 1}));
        }
        put(file, std::as_bytes(std::span{json}));
        for (const std::uint32_t word : {static_cast<std::uint32_t>(binary_.size()), kBinary}) {
            put(file, std::as_bytes(std::span{&word, 1}));
        }
        put(file, binary_);
        return file;
    }

private:
    static void put(ByteBuffer& to, ByteView bytes) { to.insert(to.end(), bytes.begin(), bytes.end()); }

    std::string view(ByteView bytes, int target) {
        std::string text = "{\"buffer\":0,\"byteOffset\":" + std::to_string(binary_.size()) +
                           ",\"byteLength\":" + std::to_string(bytes.size());
        if (target != 0) {
            text += ",\"target\":" + std::to_string(target);
        }
        append(views_, text + "}");
        put(binary_, bytes);
        binary_.resize((binary_.size() + 3) / 4 * 4);
        return std::to_string(view_count_++);
    }

    template <typename Value>
    std::string accessor(const std::vector<Value>& values, int kind, std::string_view type,
                         int target, const std::string& more = "") {
        const std::string place = view(std::as_bytes(std::span{values}), target);
        append(accessors_, "{\"bufferView\":" + place + ",\"componentType\":" + std::to_string(kind) +
                               ",\"count\":" + std::to_string(values.size()) + ",\"type\":\"" +
                               std::string{type} + "\"" + more + "}");
        return std::to_string(accessor_count_++);
    }

    std::string picture(const ByteBuffer& bytes) {
        const std::string_view kind = bytes.front() == std::byte{0xFF} ? "image/jpeg" : "image/png";
        append(images_, "{\"bufferView\":" + view(bytes, 0) + ",\"mimeType\":\"" + std::string{kind} + "\"}");
        append(textures_, "{\"source\":" + std::to_string(picture_count_) + "}");
        return std::to_string(picture_count_++);
    }

    std::string nodes_, node_numbers_, meshes_, materials_, accessors_, views_, images_, textures_;
    ByteBuffer binary_;
    std::size_t levels_ = 0;
    std::size_t view_count_ = 0;
    std::size_t accessor_count_ = 0;
    std::size_t picture_count_ = 0;
};

}  // namespace

std::optional<ByteBuffer> write_glb(std::span<const ModelLevel> levels) {
    if (levels.empty() || !std::ranges::all_of(levels, fits_together)) {
        return std::nullopt;
    }
    GlbText text;
    for (const ModelLevel& level : levels) {
        text.add(level);
    }
    ByteBuffer file = text.file();
    if (file.size() > std::numeric_limits<std::uint32_t>::max()) {
        return std::nullopt;
    }
    return file;
}

}  // namespace vw::scan
