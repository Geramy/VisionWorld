#include <VWClientCore/Look/SkinTemplate.hpp>

#include <VWSkeleton/SkinTemplate_generated.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {
namespace {

using Area = SkinTemplate::Area;
using Patch = SkinTemplate::Patch;

constexpr Area kWhole{0.0F, 0.0F, 1.0F, 1.0F};

bool is_any(const Area& area) {
    return area.left < area.right && area.top < area.bottom;
}

Area common(const Area& one, const Area& other) {
    return {std::max(one.left, other.left), std::max(one.top, other.top), std::min(one.right, other.right),
            std::min(one.bottom, other.bottom)};
}

/// The area that lies in `to` as `part` lies in `from`.
Area carried(const Area& part, const Area& from, const Area& to, bool is_turned) {
    const auto share = [](float value, float first, float last) { return (value - first) / (last - first); };
    Area shares{share(part.left, from.left, from.right), share(part.top, from.top, from.bottom),
                share(part.right, from.left, from.right), share(part.bottom, from.top, from.bottom)};
    if (is_turned) {
        std::swap(shares.left, shares.top);
        std::swap(shares.right, shares.bottom);
    }
    return {std::lerp(to.left, to.right, shares.left), std::lerp(to.top, to.bottom, shares.top),
            std::lerp(to.left, to.right, shares.right), std::lerp(to.top, to.bottom, shares.bottom)};
}

}  // namespace

std::span<const Patch> SkinTemplate::patches() {
    return tables::kSkinPatches;
}

std::vector<SkinTemplate::Step> SkinTemplate::from_skin() {
    return from_cut(kWhole);
}

std::vector<SkinTemplate::Step> SkinTemplate::from_cut(const Area& cut) {
    std::vector<Step> steps;
    for (const auto& patch : patches()) {
        const auto both = common(patch.in_skin, cut);
        if (is_any(both)) {
            steps.push_back({.from = carried(both, cut, kWhole, false),
                             .to = carried(both, patch.in_skin, patch.in_template, patch.is_turned),
                             .is_turned = patch.is_turned});
        }
    }
    return steps;
}

std::vector<SkinTemplate::Step> SkinTemplate::into_cut(const Area& cut) {
    auto steps = from_cut(cut);
    for (auto& step : steps) {
        std::swap(step.from, step.to);
    }
    return steps;
}

std::vector<SkinTemplate::Step> SkinTemplate::between(const Area& cut, const Area& wanted, const Area& to) {
    const auto both = common(cut, wanted);
    if (!is_any(both)) {
        return {};
    }
    return {{.from = carried(both, cut, kWhole, false), .to = carried(both, wanted, to, false), .is_turned = false}};
}

}  // namespace vw::client
