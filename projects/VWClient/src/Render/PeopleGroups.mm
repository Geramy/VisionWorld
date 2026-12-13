#include <VWClient/Render/PeopleGroups.hpp>

#include <algorithm>
#include <iterator>

namespace vw::client {

void PeopleGroups::clear() {
    // A body or skin of one's own may be gone by now.
    std::erase_if(groups_, [](const Group& group) {
        return group.kind.skin != nullptr || group.kind.body != &group.kind.model->body_or(nullptr);
    });
    for (auto& group : groups_) {
        group.people.clear();
    }
}

void PeopleGroups::add(const Kind& kind, Shown shown) {
    auto group = std::ranges::find(groups_, kind, &Group::kind);
    if (group == groups_.end()) {
        groups_.push_back({.kind = kind, .people = {}});
        group = std::prev(groups_.end());
    }
    group->people.push_back(shown);
}

void PeopleGroups::draw(id<MTLRenderCommandEncoder> encoder, id<MTLRenderPipelineState> pipeline,
                        PersonModel::Part part, Finish finish) const {
    [encoder setRenderPipelineState:pipeline];
    for (const auto& [kind, people, first] : groups_) {
        if (people.empty() || kind.finish != finish || (!kind.has_head && part != PersonModel::Part::Solid)) {
            continue;
        }
        kind.model->bind(encoder, kind.skin);
        kind.model->bind_level(encoder, *kind.body, kind.level, kind.skin);
        kind.model->draw(encoder, *kind.body, kind.level, part, first, people.size());
    }
}

}  // namespace vw::client
