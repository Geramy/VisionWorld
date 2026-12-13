#include <VWClient/Render/PeopleGroups.hpp>

#include <algorithm>
#include <iterator>

namespace vw::client {

void PeopleGroups::add(const Kind& kind, Shown shown) {
    const auto used = all();
    auto group = std::ranges::find(used, kind, &Group::kind);
    if (group == used.end()) {
        if (count_ == groups_.size()) {
            groups_.emplace_back();
        }
        groups_[count_].kind = kind;
        groups_[count_].people.clear();
        ++count_;
        group = std::prev(all().end());
    }
    group->people.push_back(shown);
}

void PeopleGroups::draw(id<MTLRenderCommandEncoder> encoder, id<MTLRenderPipelineState> pipeline,
                        PersonModel::Part part, Finish finish) const {
    [encoder setRenderPipelineState:pipeline];
    for (const auto& [kind, people, first] : std::span{groups_}.first(count_)) {
        if (kind.finish != finish || (!kind.has_head && part != PersonModel::Part::Solid)) {
            continue;
        }
        kind.model->bind(encoder, kind.skin);
        kind.model->bind_level(encoder, *kind.body, kind.level, kind.skin);
        kind.model->draw(encoder, *kind.body, kind.level, part, first, people.size());
    }
}

}  // namespace vw::client
