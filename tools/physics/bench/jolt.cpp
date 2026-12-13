// The yardstick Jolt Physics in the same scenes. Never linked into anything that ships.
#include "Bench.hpp"

#include <Jolt/Jolt.h>

#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayerInterfaceTable.h>
#include <Jolt/Physics/Collision/BroadPhase/ObjectVsBroadPhaseLayerFilterTable.h>
#include <Jolt/Physics/Collision/ObjectLayerPairFilterTable.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>

#include <cstdlib>

#include "Ground.hpp"

namespace vw::bench {
namespace {

constexpr JPH::ObjectLayer kStill = 0;
constexpr JPH::ObjectLayer kMoving = 1;

class JoltEngine : public IBenchEngine<JoltEngine> {
public:
    static constexpr const char* kName = "Jolt 5.7";

    explicit JoltEngine(const Scene& scene) : origin_(scene.bodies[0].place) {
        pairs_.EnableCollision(kStill, kMoving);
        pairs_.EnableCollision(kMoving, kMoving);
        layers_.MapObjectToBroadPhaseLayer(kStill, JPH::BroadPhaseLayer{0});
        layers_.MapObjectToBroadPhaseLayer(kMoving, JPH::BroadPhaseLayer{1});
        against_ = std::make_unique<JPH::ObjectVsBroadPhaseLayerFilterTable>(layers_, 2, pairs_, 2);
        world_.Init(4096, 0, 65536, 20480, layers_, *against_, pairs_);
        world_.SetGravity(JPH::Vec3::sZero());
        auto settings = world_.GetPhysicsSettings();
        settings.mNumVelocitySteps = iterations();
        world_.SetPhysicsSettings(settings);

        for (const auto& piece : Ground::pieces_around(scene)) {
            add_ground(piece);
        }
        for (const auto& body : scene.bodies) {
            add(body);
        }
        world_.OptimizeBroadPhase();
    }
    ~JoltEngine() {
        auto& bodies = world_.GetBodyInterface();
        for (const auto id : ids_) {
            bodies.RemoveBody(id);
            bodies.DestroyBody(id);
        }
    }

private:
    friend class IBenchEngine<JoltEngine>;

    /// 10 as delivered.
    [[nodiscard]] static unsigned iterations() {
        const auto* wanted = std::getenv("JOLT_ITERATIONS");
        return wanted != nullptr ? static_cast<unsigned>(std::atoi(wanted)) : 10U;
    }
    [[nodiscard]] static std::string do_settings() {
        return std::to_string(iterations()) + " iterations; swept";
    }

    [[nodiscard]] JPH::RVec3 inside(const globe::Place& place) const {
        const auto way = place - origin_;
        return {JPH::Real(way.x), JPH::Real(way.y), JPH::Real(way.z)};
    }
    [[nodiscard]] static JPH::Vec3 vector(const globe::Vector& v) {
        return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
    }

    void add_ground(const Ground& piece) {
        JPH::VertexList corners;
        JPH::IndexedTriangleList triangles;
        for (const auto& corner : piece.corners) {
            corners.emplace_back(corner[0], corner[1], corner[2]);
        }
        for (std::size_t i = 0; i < piece.triangles.size(); i += 3) {
            triangles.emplace_back(piece.triangles[i], piece.triangles[i + 1],
                                   piece.triangles[i + 2], 0);
        }
        const auto shape =
            JPH::MeshShapeSettings(std::move(corners), std::move(triangles)).Create().Get();
        JPH::BodyCreationSettings settings(shape, inside(piece.origin), JPH::Quat::sIdentity(),
                                           JPH::EMotionType::Static, kStill);
        settings.mFriction = 0.6F;
        ids_.push_back(world_.GetBodyInterface().CreateAndAddBody(
            settings, JPH::EActivation::DontActivate));
        ++grounds_;
    }

    void add(const SceneBody& body) {
        const JPH::Shape* shape = nullptr;
        if (body.form == Form::Ball) {
            shape = with_density(new JPH::SphereShape(body.size[0]), body.density);
        } else if (body.form == Form::Box) {
            shape = with_density(
                new JPH::BoxShape({body.size[0], body.size[1], body.size[2]}, 0.02F), body.density);
        } else {
            shape = with_density(new JPH::CapsuleShape(body.size[1], body.size[0]), body.density);
        }
        const JPH::Quat turn{body.turn.x, body.turn.y, body.turn.z, body.turn.w};
        JPH::BodyCreationSettings settings(
            shape, inside(body.place), turn.Normalized(),
            body.is_person ? JPH::EMotionType::Kinematic : JPH::EMotionType::Dynamic, kMoving);
        settings.mFriction = 0.6F;
        settings.mLinearDamping = 0.0F;
        settings.mAngularDamping = 0.05F;
        settings.mMotionQuality = JPH::EMotionQuality::LinearCast;
        settings.mLinearVelocity = vector(body.speed);
        settings.mMaxLinearVelocity = 2000.0F;
        ids_.push_back(
            world_.GetBodyInterface().CreateAndAddBody(settings, JPH::EActivation::Activate));
    }
    template <typename Shape>
    [[nodiscard]] static const JPH::Shape* with_density(Shape* shape, float density) {
        shape->SetDensity(density);
        return shape;
    }

    void do_lead(std::size_t i, const globe::Place& place) {
        auto& bodies = world_.GetBodyInterface();
        const auto id = ids_[grounds_ + i];
        bodies.MoveKinematic(id, inside(place), bodies.GetRotation(id), 1.0F / static_cast<float>(steps_a_second()));
    }
    void do_step() {
        JPH::BodyIDVector active;
        world_.GetActiveBodies(JPH::EBodyType::RigidBody, active);
        const auto& locks = world_.GetBodyLockInterfaceNoLock();
        for (const auto id : active) {
            auto* body = locks.TryGetBody(id);
            if (body->IsDynamic()) {
                const auto pull = globe::Ball::gravity_at(place_of(*body).from_centre());
                body->AddForce(vector(pull) / body->GetMotionProperties()->GetInverseMass());
            }
        }
        if (world_.Update(1.0F / static_cast<float>(steps_a_second()), 1, &memory_, &jobs_) != JPH::EPhysicsUpdateError::None) {
            std::fprintf(stderr, "Jolt ran out of room\n");
        }
    }
    [[nodiscard]] globe::Place place_of(const JPH::Body& body) const {
        const auto way = body.GetCenterOfMassPosition();
        return globe::Place::at(origin_.from_centre() +
                                globe::Vector{double(way.GetX()), double(way.GetY()),
                                              double(way.GetZ())});
    }
    [[nodiscard]] globe::Place do_place(std::size_t i) const {
        return place_of(
            *world_.GetBodyLockInterfaceNoLock().TryGetBody(ids_[grounds_ + i]));
    }
    [[nodiscard]] std::size_t do_awake() const {
        return world_.GetNumActiveBodies(JPH::EBodyType::RigidBody);
    }
    [[nodiscard]] static std::string do_stages() { return {}; }

    globe::Place origin_;
    JPH::ObjectLayerPairFilterTable pairs_{2};
    JPH::BroadPhaseLayerInterfaceTable layers_{2, 2};
    std::unique_ptr<JPH::ObjectVsBroadPhaseLayerFilterTable> against_;
    JPH::TempAllocatorImpl memory_{64U << 20U};
    JPH::JobSystemSingleThreaded jobs_{JPH::cMaxPhysicsJobs};
    JPH::PhysicsSystem world_;
    std::vector<JPH::BodyID> ids_;
    std::size_t grounds_ = 0;
};

}  // namespace
}  // namespace vw::bench

int main(int argc, char** argv) {
    JPH::RegisterDefaultAllocator();
    JPH::Factory::sInstance = new JPH::Factory;
    JPH::RegisterTypes();
    return vw::bench::Bench<vw::bench::JoltEngine>::main(argc, argv);
}
