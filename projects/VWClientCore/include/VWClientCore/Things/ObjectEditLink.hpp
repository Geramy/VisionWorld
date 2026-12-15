#pragma once

#include <VWClientCore/Things/ThingGrip.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Things/Thing.hpp>

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <variant>
#include <vector>

namespace vw::client {

/// Thread-safe state and actions for the in-world Second Life–style Object Edit Mode inspector.
class ObjectEditLink {
public:
    struct View {
        ThingId thing{};
        std::uint64_t revision = 0;
        bool exists = false;
        bool is_own = false;
        bool has_model = false;
        bool mesh_bvh_loaded = false;
        std::string name{};
        std::string owner_name{};
        std::uint32_t vertices = 0;
        std::uint32_t triangles = 0;
        std::uint32_t physics_triangles = 0;
        std::uint32_t materials = 1;
        std::uint32_t complexity = 1;
        float pos_x = 0.0F;
        float pos_y = 0.0F;
        float pos_z = 0.0F;
        float size_x = 1.0F;
        float size_y = 1.0F;
        float size_z = 1.0F;
        float yaw_deg = 0.0F;
        things::Hold hold = things::Hold::Fixed;
        bool interactable = false;
        things::CollisionShape collision = things::CollisionShape::Auto;
    };

    struct SetHold { ThingId thing{}; things::Hold hold = things::Hold::Fixed; };
    struct SetInteractable { ThingId thing{}; bool interactable = false; };
    struct SetCollision { ThingId thing{}; things::CollisionShape collision = things::CollisionShape::Auto; };
    struct SetTransform {
        ThingId thing{};
        float pos_x = 0.0F, pos_y = 0.0F, pos_z = 0.0F;
        float size_x = 1.0F, size_y = 1.0F, size_z = 1.0F;
        float yaw_deg = 0.0F;
    };
    struct StartGrip { ThingId thing{}; GripWay way = GripWay::Move; };
    struct Remove { ThingId thing{}; };

    using Command = std::variant<SetHold, SetInteractable, SetCollision, SetTransform, StartGrip, Remove>;

    void select(ThingId thing) {
        const std::scoped_lock lock{mutex_};
        selected_ = thing;
        if (view_->thing != thing) {
            auto next = std::make_shared<View>();
            next->thing = thing;
            next->revision = view_->revision + 1U;
            view_ = std::move(next);
        }
    }

    [[nodiscard]] ThingId selected() const {
        const std::scoped_lock lock{mutex_};
        return selected_;
    }

    void publish(View next) {
        const std::scoped_lock lock{mutex_};
        next.revision = view_->revision + 1U;
        view_ = std::make_shared<const View>(std::move(next));
    }

    [[nodiscard]] std::shared_ptr<const View> view() const {
        const std::scoped_lock lock{mutex_};
        return view_;
    }

    void send(Command command) { static_cast<void>(commands_.post(std::move(command))); }

    [[nodiscard]] std::vector<Command> take_commands() {
        std::vector<Command> out;
        while (auto cmd = commands_.take()) {
            out.push_back(std::move(*cmd));
        }
        return out;
    }

private:
    mutable std::mutex mutex_;
    ThingId selected_{};
    std::shared_ptr<const View> view_ = std::make_shared<const View>();
    Mailbox<Command> commands_;
};

}  // namespace vw::client
