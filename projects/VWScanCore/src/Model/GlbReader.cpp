#include <VWScanCore/Model/GlbReader.hpp>

#include "GlbNumbers.hpp"
#include "GlbShapes.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace vw::scan {
namespace {

constexpr std::array kMagic{std::byte{'g'}, std::byte{'l'}, std::byte{'T'}, std::byte{'F'}};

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
            visit(data_.entry("nodes", node.number), node.place);
        }
        shapes_.finish();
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

    void visit(const flexbuffers::Map& node, const GlbPlace& outside) {
        const GlbPlace place = outside * GlbPlace(node);
        if (const auto mesh = GlbNumbers::whole(node["mesh"])) {
            const bool has_bones = !node["skin"].IsNull();
            model_.has_skeleton = model_.has_skeleton || has_bones;
            const auto level = std::max(level_of(node["name"].AsString().str()),
                                        level_of(data_.entry("meshes", *mesh)["name"].AsString().str()));
            // Where its bones are decides, and not where the mesh is.
            shapes_.add_mesh(*mesh, level, has_bones ? GlbPlace{} : place);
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
