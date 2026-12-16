#include <VWScanCore/Model/GlbReader.hpp>

#include "GlbAnimations.hpp"
#include "GlbNumbers.hpp"
#include "GlbShapes.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>

namespace vw::scan {
namespace {

constexpr std::array kMagic{std::byte{'g'}, std::byte{'l'}, std::byte{'T'}, std::byte{'F'}};
constexpr std::size_t kMaxNamedParts = 255;

std::string base_part_name(const std::string& name) {
    const std::size_t size = name.size();
    if (size >= 5 && name.compare(size - 5, 4, "_LOD") == 0 && name.back() >= '0' && name.back() <= '9') {
        return name.substr(0, size - 5);
    }
    return name;
}

std::size_t level_of(const std::string& name, std::size_t levels) {
    const std::size_t size = name.size();
    if (size < 5 || name.compare(size - 5, 4, "_LOD") != 0 || name.back() < '0' || name.back() > '9') {
        return 0;
    }
    const auto level = static_cast<std::size_t>(name.back() - '0');
    return level < levels ? level : throw ModelStop{ModelTrouble::kTooManyLevels};
}

/// Goes through all that stands in the scene.
class GlbWalk {
public:
    GlbWalk(const GlbData& data, Model& model) : data_(data), model_(model), shapes_(data, model) {}

    void run() {
        const std::size_t scene = GlbNumbers::whole(data_.root()["scene"]).value_or(0);
        add(data_.entry("scenes", scene)["nodes"], {});
        while (!waiting_.empty()) {
            const Node node = waiting_.back();
            waiting_.pop_back();
            visit(node.number, data_.entry("nodes", node.number), node.place);
        }
        shapes_.finish();
        GlbAnimations::read(data_, node_rest_, model_);
    }

private:
    struct Node {
        std::size_t number = 0;
        GlbPlace place;
    };

    void add(flexbuffers::Reference list, const GlbPlace& place) {
        const auto numbers = list.AsVector();
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            const std::size_t node = GlbNumbers::needed(numbers[i]);
            if (node >= seen_.size() || seen_[node]) {
                throw ModelStop{ModelTrouble::kDamaged};
            }
            seen_[node] = true;
            waiting_.push_back({node, place});
        }
    }

    std::uint8_t register_part(std::size_t node_index, const flexbuffers::Map& node,
                               const GlbPlace& outside, const GlbPlace& place,
                               const std::string& raw_name) {
        const std::string name = base_part_name(raw_name);
        if (name.empty()) {
            return 0;
        }
        auto it = part_ids_.find(name);
        std::uint8_t part_id = 0;
        if (it != part_ids_.end()) {
            part_id = it->second;
        } else if (model_.parts.size() < kMaxNamedParts) {
            part_id = static_cast<std::uint8_t>(model_.parts.size() + 1);
            model_.parts.push_back({name, place.point({0.0F, 0.0F, 0.0F})});
            part_ids_.emplace(name, part_id);
        }
        if (part_id != 0) {
            const auto t = GlbNumbers::list<3>(node["translation"], {0.0F, 0.0F, 0.0F});
            const auto r = GlbNumbers::list<4>(node["rotation"], {0.0F, 0.0F, 0.0F, 1.0F});
            const float len = std::hypot(std::hypot(r[0], r[1]), std::hypot(r[2], r[3]));
            const avatar::Rotation rot = len > 1e-6F
                                             ? avatar::Rotation{r[0] / len, r[1] / len, r[2] / len, r[3] / len}
                                             : avatar::Rotation{};
            node_rest_.try_emplace(node_index, GlbAnimations::NodeRest{part_id, outside, t, rot});
        }
        return part_id;
    }

    void visit(std::size_t node_index, const flexbuffers::Map& node, const GlbPlace& outside) {
        const GlbPlace place = outside * GlbPlace(node);
        if (const auto mesh = GlbNumbers::whole(node["mesh"])) {
            const bool has_bones = !node["skin"].IsNull();
            model_.has_skeleton = model_.has_skeleton || has_bones;
            const std::string node_name = node["name"].AsString().str();
            const std::string mesh_name = data_.entry("meshes", *mesh)["name"].AsString().str();
            const auto level = std::max(level_of(node_name), level_of(mesh_name));
            const auto part_id = register_part(node_index, node, outside, place,
                                               node_name.empty() ? mesh_name : node_name);
            // Where its bones are decides, and not where the mesh is.
            shapes_.add_mesh(*mesh, level, has_bones ? GlbPlace{} : place, part_id);
        }
        add(node["children"], place);
    }

    [[nodiscard]] std::size_t level_of(const std::string& name) const {
        return vw::scan::level_of(name, data_.limits().levels);
    }

    const GlbData& data_;
    Model& model_;
    GlbShapes shapes_;
    /// A list instead of calls into each other: a chain of nodes may be very long.
    std::vector<Node> waiting_;
    std::vector<bool> seen_ = std::vector<bool>(data_.count("nodes"));
    std::unordered_map<std::string, std::uint8_t> part_ids_;
    std::unordered_map<std::size_t, GlbAnimations::NodeRest> node_rest_;
};

}  // namespace

bool GlbReader::do_knows(ByteView file, std::string_view /*ending*/) {
    return file.size() >= kMagic.size() && std::ranges::equal(file.first(kMagic.size()), kMagic);
}

Model GlbReader::do_read(ByteView file, const ModelLimits& limits) {
    const GlbData data(file, limits);
    Model model;
    GlbWalk(data, model).run();
    // Parts without triangles leave a level empty.
    std::erase_if(model.levels, [](const auto& level) { return level.corners.empty(); });
    return model;
}

}  // namespace vw::scan
