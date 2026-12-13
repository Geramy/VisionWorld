// The yardstick Box3D in the same scenes. Never linked into anything that ships.
#include "Bench.hpp"
#include "Ground.hpp"

#include <box3d/box3d.h>

#include <cstdlib>

namespace vw::bench {
namespace {

class Box3dEngine : public IBenchEngine<Box3dEngine> {
public:
    static constexpr const char* kName = "Box3D";

    explicit Box3dEngine(const Scene& scene) : origin_(scene.bodies[0].place) {
        auto settings = b3DefaultWorldDef();
        settings.gravity = {0.0F, 0.0F, 0.0F};
        settings.workerCount = 1;
        settings.maximumLinearSpeed = 2000.0F;
        world_ = b3CreateWorld(&settings);
        for (auto& piece : Ground::pieces_around(scene)) {
            add_ground(piece);
        }
        for (const auto& body : scene.bodies) {
            add(body);
        }
    }
    ~Box3dEngine() {
        b3DestroyWorld(world_);
        for (auto* mesh : meshes_) {
            b3DestroyMesh(mesh);
        }
    }

private:
    friend class IBenchEngine<Box3dEngine>;

    /// 4 as recommended.
    [[nodiscard]] static int parts() {
        const auto* wanted = std::getenv("BOX3D_PARTS");
        return wanted != nullptr ? std::atoi(wanted) : 4;
    }
    [[nodiscard]] static std::string do_settings() { return std::to_string(parts()) + " parts"; }

    [[nodiscard]] b3Pos inside(const globe::Place& place) const {
        const auto way = place - origin_;
        b3Pos at;
        at.x = static_cast<decltype(at.x)>(way.x);
        at.y = static_cast<decltype(at.y)>(way.y);
        at.z = static_cast<decltype(at.z)>(way.z);
        return at;
    }
    [[nodiscard]] globe::Place outside(const b3Pos& at) const {
        return globe::Place::at(origin_.from_centre() + globe::Vector{double(at.x), double(at.y),
                                                                      double(at.z)});
    }
    [[nodiscard]] static b3Vec3 vector(const globe::Vector& v) {
        return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
    }

    void add_ground(Ground& piece) {
        std::vector<std::int32_t> triangles{piece.triangles.begin(), piece.triangles.end()};
        b3MeshDef mesh{};
        mesh.vertices = reinterpret_cast<b3Vec3*>(piece.corners.data());
        mesh.vertexCount = static_cast<int>(piece.corners.size());
        mesh.indices = triangles.data();
        mesh.triangleCount = static_cast<int>(triangles.size() / 3);
        mesh.useMedianSplit = true;
        mesh.identifyEdges = true;
        meshes_.push_back(b3CreateMesh(&mesh, nullptr, 0));
        auto body = b3DefaultBodyDef();
        body.position = inside(piece.origin);
        auto shape = b3DefaultShapeDef();
        shape.baseMaterial.friction = 0.6F;
        b3CreateMeshShape(b3CreateBody(world_, &body), &shape, meshes_.back(), {1.0F, 1.0F, 1.0F});
    }

    void add(const SceneBody& body) {
        auto settings = b3DefaultBodyDef();
        settings.type = body.is_person ? b3_kinematicBody : b3_dynamicBody;
        settings.position = inside(body.place);
        settings.rotation =
            b3NormalizeQuat({{body.turn.x, body.turn.y, body.turn.z}, body.turn.w});
        settings.linearVelocity = vector(body.speed);
        settings.angularDamping = 0.05F;
        const auto id = b3CreateBody(world_, &settings);
        auto shape = b3DefaultShapeDef();
        shape.density = body.density;
        shape.baseMaterial.friction = 0.6F;
        if (body.form == Form::Ball) {
            const b3Sphere ball{{0.0F, 0.0F, 0.0F}, body.size[0]};
            b3CreateSphereShape(id, &shape, &ball);
        } else if (body.form == Form::Box) {
            const auto hull = b3MakeBoxHull(body.size[0], body.size[1], body.size[2]);
            b3CreateHullShape(id, &shape, &hull.base);
        } else {
            const b3Capsule capsule{
                {0.0F, -body.size[1], 0.0F}, {0.0F, body.size[1], 0.0F}, body.size[0]};
            b3CreateCapsuleShape(id, &shape, &capsule);
        }
        ids_.push_back(id);
        are_free_.push_back(!body.is_person);
    }

    void do_lead(std::size_t i, const globe::Place& place) {
        const auto way = place - outside(b3Body_GetPosition(ids_[i]));
        b3Body_SetLinearVelocity(ids_[i], vector(way * steps_a_second()));
    }
    void do_step() {
        for (std::size_t i = 0; i < ids_.size(); ++i) {
            if (are_free_[i] && b3Body_IsAwake(ids_[i])) {
                const auto pull =
                    globe::Ball::gravity_at(outside(b3Body_GetWorldCenter(ids_[i])).from_centre());
                b3Body_ApplyForceToCenter(
                    ids_[i], b3MulSV(b3Body_GetMass(ids_[i]), vector(pull)), false);
            }
        }
        b3World_Step(world_, 1.0F / static_cast<float>(steps_a_second()), parts());
    }
    [[nodiscard]] globe::Place do_place(std::size_t i) const {
        return outside(b3Body_GetPosition(ids_[i]));
    }
    [[nodiscard]] std::size_t do_awake() const {
        return static_cast<std::size_t>(b3World_GetAwakeBodyCount(world_));
    }
    [[nodiscard]] static std::string do_stages() { return {}; }

    globe::Place origin_;
    b3WorldId world_;
    std::vector<b3MeshData*> meshes_;
    std::vector<b3BodyId> ids_;
    std::vector<bool> are_free_;
};

}  // namespace
}  // namespace vw::bench

int main(int argc, char** argv) {
    return vw::bench::Bench<vw::bench::Box3dEngine>::main(argc, argv);
}
