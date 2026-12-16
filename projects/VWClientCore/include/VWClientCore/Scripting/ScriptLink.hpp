#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Things/ThingAnim.hpp>
#include <VWShared/Things/ThingScript.hpp>

#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::client {

/// Thread-safe bridge between the in-world Script IDE UI and the network thread.
class ScriptLink {
public:
    struct View {
        ThingId thing{};
        std::optional<things::ScriptState> state;
        std::uint64_t revision = 0;
    };

    void open(ThingId thing) {
        const std::scoped_lock lock{mutex_};
        View next{};
        next.thing = thing;
        next.revision = view_->revision + 1;
        view_ = std::make_shared<const View>(std::move(next));
        add({.thing = thing, .action = things::ScriptAction::Load});
    }

    void send(things::ScriptRequest request) {
        const std::scoped_lock lock{mutex_};
        if (request.thing == ThingId{}) { request.thing = view_->thing; }
        if (request.thing != ThingId{}) { add(std::move(request)); }
    }

    [[nodiscard]] std::shared_ptr<const View> view() const {
        const std::scoped_lock lock{mutex_};
        return view_;
    }

    [[nodiscard]] std::vector<things::ScriptRequest> take_wishes() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(wishes_, {});
    }

    void show(const things::ScriptState& state) {
        const std::scoped_lock lock{mutex_};
        if (state.thing != view_->thing) { return; }
        View next{};
        next.thing = state.thing;
        next.state = state;
        next.revision = view_->revision + 1;
        view_ = std::make_shared<const View>(std::move(next));
    }

    /// Queues a player click on a placed object / named mesh part to send to the server.
    void click_part(things::ThingClick click) {
        const std::scoped_lock lock{mutex_};
        if (clicks_.size() < kMostClicks && click.thing != ThingId{}) {
            clicks_.push_back(std::move(click));
        }
    }

    [[nodiscard]] std::vector<things::ThingClick> take_clicks() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(clicks_, {});
    }

    /// Publishes an incoming server animation / part-solidity update for the render thread.
    void push_anim(things::ThingAnimState state) {
        const std::scoped_lock lock{mutex_};
        if (anims_.size() >= kMostAnims) { anims_.erase(anims_.begin()); }
        anims_.push_back(std::move(state));
    }

    [[nodiscard]] std::vector<things::ThingAnimState> take_anims() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(anims_, {});
    }

private:
    static constexpr std::size_t kMostWishes = 16;
    static constexpr std::size_t kMostClicks = 32;
    static constexpr std::size_t kMostAnims = 128;

    void add(things::ScriptRequest wish) {
        if (wishes_.size() < kMostWishes) { wishes_.push_back(std::move(wish)); }
    }

    mutable std::mutex mutex_;
    std::shared_ptr<const View> view_ = std::make_shared<const View>();
    std::vector<things::ScriptRequest> wishes_;
    std::vector<things::ThingClick> clicks_;
    std::vector<things::ThingAnimState> anims_;
};

}  // namespace vw::client
