#include <VWScanCore/Model/ReadGlb.hpp>

#include "GlbData.hpp"
#include "GlbPlace.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::scan {
namespace {

using avatar::Vector3;

struct Part {
    std::size_t node = 0;
    GlbPlace place;
};

class GlbReader {
public:
    GlbReader(ByteView file, const GlbLimits& limits) : data_(file, limits), limits_(limits) {}

    std::vector<ModelLevel> read() {
        // A list of its own instead of calls into each other: a chain of nodes may be very long.
        std::vector<Part> waiting;
        std::vector<bool> seen(data_.count("nodes"));
        const auto add = [&](flexbuffers::Reference list, const GlbPlace& place) {
            const auto numbers = list.AsVector();
            for (std::size_t i = 0; i < numbers.size(); ++i) {
                const std::size_t node = needed_number(numbers[i]);
                if (node >= seen.size() || seen[node]) {
                    throw GlbStop{GlbTrouble::kDamaged};
                }
                seen[node] = true;
                waiting.push_back({node, place});
            }
        };
        const std::size_t scene = whole_number(data_.root()["scene"]).value_or(0);
        add(data_.entry("scenes", scene)["nodes"], {});
        while (!waiting.empty()) {
            const Part part = waiting.back();
            waiting.pop_back();
            const flexbuffers::Map node = data_.entry("nodes", part.node);
            const GlbPlace place = part.place * GlbPlace(node);
            if (const auto mesh = whole_number(node["mesh"])) {
                if (!node["skin"].IsNull()) {
                    throw GlbStop{GlbTrouble::kNotSupported};
                }
                add_mesh(*mesh, node["name"].AsString().str(), place);
            }
            add(node["children"], place);
        }
        check_whole();
        return std::move(levels_);
    }

private:
    std::size_t level_of(const std::string& name) const {
        const std::size_t size = name.size();
        if (size < 5 || name.compare(size - 5, 4, "_LOD") != 0 || name.back() < '0' || name.back() > '9') {
            return 0;
        }
        const auto level = static_cast<std::size_t>(name.back() - '0');
        return level < limits_.levels ? level : throw GlbStop{GlbTrouble::kTooManyLevels};
    }

    void add_mesh(std::size_t number, const std::string& node_name, const GlbPlace& place) {
        const flexbuffers::Map mesh = data_.entry("meshes", number);
        const std::size_t level = std::max(level_of(node_name), level_of(mesh["name"].AsString().str()));
        if (levels_.size() <= level) {
            levels_.resize(level + 1);
            materials_.resize(level + 1);
        }
        const auto parts = mesh["primitives"].AsVector();
        for (std::size_t i = 0; i < parts.size(); ++i) {
            add_part(level, parts[i].AsMap(), place);
        }
    }

    void add_part(std::size_t number, const flexbuffers::Map& part, const GlbPlace& place) {
        constexpr std::size_t kTriangles = 4;
        ModelLevel& level = levels_[number];
        const flexbuffers::Map lists = part["attributes"].AsMap();
        if (whole_number(part["mode"]).value_or(kTriangles) != kTriangles || part["indices"].IsNull() ||
            lists["NORMAL"].IsNull()) {
            throw GlbStop{GlbTrouble::kNotSupported};
        }
        const auto points = data_.triples(needed_number(lists["POSITION"]));
        const auto normals = data_.triples(needed_number(lists["NORMAL"]));
        const auto picture_places = lists["TEXCOORD_0"].IsNull()
                                        ? std::vector<std::array<float, 2>>(points.size())
                                        : data_.pairs(needed_number(lists["TEXCOORD_0"]));
        auto corners = data_.corners(needed_number(part["indices"]));
        if (normals.size() != points.size() || picture_places.size() != points.size() ||
            corners.size() % 3 != 0 ||
            std::ranges::any_of(corners, [&](std::uint32_t at) { return at >= points.size(); })) {
            throw GlbStop{GlbTrouble::kDamaged};
        }
        triangles_ += corners.size() / 3;
        points_ += points.size();
        if (triangles_ > limits_.triangles || points_ > limits_.triangles * 3) {
            throw GlbStop{GlbTrouble::kTooManyTriangles};
        }
        use_material(number, whole_number(part["material"]));

        const auto first = static_cast<std::uint32_t>(level.points.size());
        for (std::size_t i = 0; i < points.size(); ++i) {
            level.points.push_back(place.point(points[i]));
            level.normals.push_back(place.direction(normals[i]));
        }
        level.picture_places.insert(level.picture_places.end(), picture_places.begin(), picture_places.end());
        if (place.is_mirror()) {
            for (std::size_t i = 0; i < corners.size(); i += 3) {
                std::swap(corners[i + 1], corners[i + 2]);
            }
        }
        for (const std::uint32_t corner : corners) {
            level.corners.push_back(first + corner);
        }
    }

    void use_material(std::size_t number, std::optional<std::size_t> material) {
        auto& used = materials_[number];
        if (used) {
            if (*used != material) {
                throw GlbStop{GlbTrouble::kManyMaterials};
            }
            return;
        }
        used = material;
        if (material) {
            const flexbuffers::Map found = data_.entry("materials", *material);
            levels_[number].color_picture =
                data_.picture(found["pbrMetallicRoughness"].AsMap()["baseColorTexture"]);
            levels_[number].normal_picture = data_.picture(found["normalTexture"]);
        }
    }

    void check_whole() const {
        if (levels_.empty()) {
            throw GlbStop{GlbTrouble::kNothingInside};
        }
        for (const ModelLevel& level : levels_) {
            if (level.corners.empty()) {
                throw GlbStop{GlbTrouble::kDamaged};
            }
            const auto is_finite = [](const std::array<float, 2>& p) {
                return std::isfinite(p[0]) && std::isfinite(p[1]);
            };
            if (!std::ranges::all_of(level.picture_places, is_finite)) {
                throw GlbStop{GlbTrouble::kDamaged};
            }
            for (const auto side : {&Vector3::x, &Vector3::y, &Vector3::z}) {
                float low = level.points.front().*side;
                float high = low;
                for (const Vector3& point : level.points) {
                    if (!std::isfinite(point.*side)) {
                        throw GlbStop{GlbTrouble::kDamaged};
                    }
                    low = std::min(low, point.*side);
                    high = std::max(high, point.*side);
                }
                if (!(high - low <= limits_.longest_side_metres)) {
                    throw GlbStop{GlbTrouble::kTooWide};
                }
            }
        }
    }

    GlbData data_;
    GlbLimits limits_;
    std::vector<ModelLevel> levels_;
    /// For each level the one material of all its parts, once the first part is there.
    std::vector<std::optional<std::optional<std::size_t>>> materials_;
    std::size_t triangles_ = 0;
    std::size_t points_ = 0;
};

}  // namespace

GlbReading read_glb(ByteView file, const GlbLimits& limits) {
    try {
        return {GlbReader(file, limits).read(), GlbTrouble::kNone};
    } catch (const GlbStop& stop) {
        return {{}, stop.why};
    }
}

std::string_view words_for(GlbTrouble trouble) {
    switch (trouble) {
        case GlbTrouble::kNone: return "The model is fine.";
        case GlbTrouble::kNotGlb: return "This is not a .glb file.";
        case GlbTrouble::kDamaged: return "The file is damaged.";
        case GlbTrouble::kFileTooLarge: return "The file is too large.";
        case GlbTrouble::kTooManyTriangles: return "The model has too many triangles.";
        case GlbTrouble::kTooManyLevels: return "The model has too many levels of detail.";
        case GlbTrouble::kPictureTooLarge: return "A picture of the model is too large.";
        case GlbTrouble::kTooWide: return "The model is too big.";
        case GlbTrouble::kNothingInside: return "There is no model in the file.";
        case GlbTrouble::kNeedsOtherFiles: return "The model needs other files. Save it as one .glb file.";
        case GlbTrouble::kManyMaterials: return "Give each level of the model one material only.";
        case GlbTrouble::kNotSupported: return "The model uses something that is not supported.";
    }
    return "The file is damaged.";
}

}  // namespace vw::scan
