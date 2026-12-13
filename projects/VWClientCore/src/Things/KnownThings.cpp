#include <VWClientCore/Things/KnownThings.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {

using things::Thing;

void KnownThings::operator()(const packets::VWThingsPacket& packet) {
    const auto& news = packet.news();
    ++change_count_;
    learn(news.owners);
    const auto found = squares_.find(news.square);
    std::map<ThingId, Thing> known;
    if (!news.starts_over && found != squares_.end()) {
        for (const auto& thing : *found->second) {
            known.emplace_hint(known.end(), thing.id, thing);
        }
    }
    for (const auto& thing : news.things) {
        known.insert_or_assign(thing.id, thing);
    }
    for (const auto id : news.gone) {
        known.erase(id);
    }
    if (known.empty()) {
        squares_.erase(news.square);
        return;
    }
    auto things = std::make_shared<std::vector<Thing>>();
    things->reserve(known.size());
    for (const auto& [id, thing] : known) {
        things->push_back(thing);
    }
    squares_.insert_or_assign(news.square, std::move(things));
}

void KnownThings::learn(const std::map<PersonId, std::string>& owners) {
    const auto is_known = [this](const auto& owner) {
        const auto found = owners_->find(owner.first);
        return found != owners_->end() && found->second == owner.second;
    };
    if (std::ranges::all_of(owners, is_known)) {
        return;
    }
    auto all = *owners_;
    for (const auto& [person, name] : owners) {
        all.insert_or_assign(person, name);
    }
    owners_ = std::make_shared<const std::map<PersonId, std::string>>(std::move(all));
}

const Thing* KnownThings::find_in(const Squares& squares, ThingId id) {
    for (const auto& [square, things] : squares) {
        const auto found = std::ranges::lower_bound(*things, id, {}, &Thing::id);
        if (found != things->end() && found->id == id) {
            return &*found;
        }
    }
    return nullptr;
}

}  // namespace vw::client
