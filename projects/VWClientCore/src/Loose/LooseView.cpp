#include <VWClientCore/Loose/LooseView.hpp>

#include <VWLoose/News/LooseMoveWire.hpp>
#include <VWLoose/News/LooseWire.hpp>
#include <VWPhysics/World/Settings.hpp>

namespace vw::client {

void LooseView::hear(const packets::VWLooseNewsPacket& packet) {
    const auto& news = packet.news();
    const auto at = take_time(news.server_tick);
    for (const auto& thing : news.things) {
        if (const auto view = loose::LooseWire::read(thing)) {
            hear(*view, at);
        }
    }
    for (const auto& holder : news.holders) {
        const physics::BodyId thing{holder.thing()};
        if (holder.player() == 0) {
            holders_.erase(thing);
            free_since_[thing] = at;
        } else {
            holders_[thing] = PlayerId{holder.player()};
            free_since_.erase(thing);
        }
    }
    for (const auto thing : news.gone) {
        known_.erase(physics::BodyId{thing});
        holders_.erase(physics::BodyId{thing});
        free_since_.erase(physics::BodyId{thing});
    }
}

void LooseView::hear(const packets::VWLooseMovesPacket& packet) {
    const auto at = take_time(packet.server_tick());
    for (const auto& move : packet.moves()) {
        const auto view = loose::LooseMoveWire::read(move, packet.origin());
        // Of what is new or gone the sure news tells.
        if (view && known_.contains(view->card.body)) {
            hear(*view, at);
        }
    }
}

void LooseView::hear(const physics::BodyView& view, double at) {
    auto& known = known_[view.card.body];
    known.kind = view.card.kind;
    known.motion.hear({.at = at,
                       .place = view.place,
                       .turn = view.turn,
                       .speed = view.speed,
                       .spin = view.spin,
                       .is_at_rest = view.is_asleep},
                      server_now());
}

void LooseView::advance(float seconds) {
    now_ += seconds;
    shown_.clear();
    for (auto& [thing, known] : known_) {
        known.motion.advance(seconds, server_now());
        const auto moment = known.motion.shown();
        const auto holder = holders_.find(thing);
        shown_.push_back({thing, known.kind, moment.place, moment.turn,
                          holder == holders_.end() ? std::nullopt : std::optional{holder->second}});
    }
}

std::optional<ThingPath::Moment> LooseView::last_word(physics::BodyId thing) const {
    const auto found = known_.find(thing);
    return found == known_.end() ? std::nullopt : std::optional{found->second.motion.last_word()};
}

std::optional<PlayerId> LooseView::holder_of(physics::BodyId thing) const {
    const auto found = holders_.find(thing);
    return found == holders_.end() ? std::nullopt : std::optional{found->second};
}

std::optional<double> LooseView::free_since(physics::BodyId thing) const {
    const auto found = free_since_.find(thing);
    return found == free_since_.end() ? std::nullopt : std::optional{found->second};
}

void LooseView::take_over(physics::BodyId thing, const ThingPath::Moment& shown) {
    if (const auto found = known_.find(thing); found != known_.end()) {
        found->second.motion.take_over(shown);
    }
}

double LooseView::take_time(std::uint32_t tick) {
    if (!first_tick_) {
        first_tick_ = tick;
    }
    const auto ticks = static_cast<std::int32_t>(tick - *first_tick_);
    const auto at = static_cast<double>(ticks) / physics::Settings::kStepsPerSecond;
    lag_.add(now_ - at, now_);
    return at;
}

}  // namespace vw::client
