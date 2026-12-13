#import "PlaygroundScene.h"

#include <memory>
#include <unordered_map>
#include <vector>

using vw::physics::KindId;
using vw::physics::Real3;
using vw::playground::Playground;

namespace {

SCNVector3 vector(const Real3& v) { return SCNVector3Make(v.x, v.y, v.z); }

NSColor* colour_of(KindId kind) {
    switch (static_cast<int>(kind)) {
        case 1: return [NSColor colorWithRed:0.90 green:0.35 blue:0.20 alpha:1];
        case 2: return [NSColor colorWithRed:0.80 green:0.62 blue:0.38 alpha:1];
        case 3: return [NSColor colorWithRed:0.35 green:0.60 blue:0.75 alpha:1];
        case 4: return [NSColor colorWithRed:0.65 green:0.45 blue:0.28 alpha:1];
        default: return [NSColor colorWithWhite:0.25 alpha:1];
    }
}

SCNGeometry* shape_of(KindId kind) {
    SCNGeometry* shape = nil;
    switch (static_cast<int>(kind)) {
        case 2: shape = [SCNBox boxWithWidth:0.5 height:0.5 length:0.5 chamferRadius:0.015]; break;
        case 3: shape = [SCNCapsule capsuleWithCapRadius:0.15 height:0.9]; break;
        case 4: shape = [SCNBox boxWithWidth:1.0 height:0.1 length:0.3 chamferRadius:0.01]; break;
        default: shape = [SCNSphere sphereWithRadius:0.15]; break;
    }
    shape.firstMaterial.diffuse.contents = colour_of(kind);
    shape.firstMaterial.lightingModelName = SCNLightingModelPhysicallyBased;
    shape.firstMaterial.roughness.contents = @0.7;
    return shape;
}

/// The same triangles that things stand on.
SCNNode* ground_of(const Playground& playground) {
    using namespace vw::physics;
    auto* ground = [SCNNode node];
    for (const auto& window : GroundShelf::windows_around(playground.middle(), 60.0F)) {
        std::vector<float> heights(GroundWindow::kCorners);
        static_cast<void>(playground.meadow().heights(
            window, std::span<float, GroundWindow::kCorners>{heights}));
        const auto patch = GroundPatch::of(window, heights, true);
        const auto origin = Real3::from(patch.origin - playground.middle());
        std::vector<SCNVector3> places;
        std::vector<SCNVector3> normals;
        std::vector<std::uint32_t> corners;
        const auto add = [&](const Real3& a, const Real3& b, const Real3& c) {
            const auto normal = (b - a).cross(c - a).normalized();
            for (const auto& corner : {a, b, c}) {
                corners.push_back(static_cast<std::uint32_t>(places.size()));
                places.push_back(vector(origin + corner));
                normals.push_back(vector(normal));
            }
        };
        for (std::uint32_t row = 0; row < GroundWindow::kCells; ++row) {
            for (std::uint32_t column = 0; column < GroundWindow::kCells; ++column) {
                add(patch.corner(column, row), patch.corner(column, row + 1),
                    patch.corner(column + 1, row));
                add(patch.corner(column + 1, row + 1), patch.corner(column + 1, row),
                    patch.corner(column, row + 1));
            }
        }
        auto* element = [SCNGeometryElement
            geometryElementWithData:[NSData dataWithBytes:corners.data() length:corners.size() * 4]
                      primitiveType:SCNGeometryPrimitiveTypeTriangles
                     primitiveCount:static_cast<NSInteger>(corners.size() / 3)
                      bytesPerIndex:4];
        const auto count = static_cast<NSInteger>(places.size());
        auto* geometry = [SCNGeometry
            geometryWithSources:@[
                [SCNGeometrySource geometrySourceWithVertices:places.data() count:count],
                [SCNGeometrySource geometrySourceWithNormals:normals.data() count:count]
            ]
                       elements:@[ element ]];
        geometry.firstMaterial.diffuse.contents =
            [NSColor colorWithRed:0.36 green:0.50 blue:0.27 alpha:1];
        geometry.firstMaterial.lightingModelName = SCNLightingModelPhysicallyBased;
        geometry.firstMaterial.roughness.contents = @1.0;
        geometry.firstMaterial.doubleSided = YES;
        [ground addChildNode:[SCNNode nodeWithGeometry:geometry]];
    }
    return ground;
}

}  // namespace

@implementation PlaygroundScene {
    std::unique_ptr<Playground> _playground;
    std::unordered_map<std::uint32_t, SCNNode*> _nodes;
}

- (instancetype)init {
    self = [super init];
    _playground = std::make_unique<Playground>();
    _scene = [SCNScene scene];
    _scene.background.contents = [NSColor colorWithRed:0.62 green:0.76 blue:0.90 alpha:1];
    _scene.lightingEnvironment.contents = [NSColor colorWithWhite:0.75 alpha:1];

    // Things keep the axes of the planet. Only this node turns them so that up is up here.
    const auto back = vw::physics::Turn::upright(_playground->up(), _playground->east()).back();
    _planet = [SCNNode node];
    _planet.orientation = SCNVector4Make(back.x, back.y, back.z, back.w);
    [_scene.rootNode addChildNode:_planet];
    [_planet addChildNode:ground_of(*_playground)];

    auto* sun = [SCNNode node];
    sun.light = [SCNLight light];
    sun.light.type = SCNLightTypeDirectional;
    sun.light.intensity = 1400;
    sun.light.castsShadow = YES;
    sun.light.shadowMapSize = CGSizeMake(4096, 4096);
    sun.light.orthographicScale = 25;
    sun.light.maximumShadowDistance = 80;
    sun.position = SCNVector3Make(15, 30, 20);
    [sun lookAt:SCNVector3Make(0, 0, 0)];
    [_scene.rootNode addChildNode:sun];

    _camera = [SCNNode node];
    _camera.camera = [SCNCamera camera];
    _camera.camera.zNear = 0.05;
    _camera.camera.zFar = 200;
    _camera.position = SCNVector3Make(0, 3, 13);
    [_scene.rootNode addChildNode:_camera];
    return self;
}

- (Playground&)playground { return *_playground; }

- (void)start:(NSString*)name {
    if ([name isEqual:@"heap"]) {
        _playground->drop_heap(300);
    } else {
        _playground->build_tower(15);
        _playground->build_pyramid(10);
        _playground->build_wall();
    }
}

- (void)lookTo:(double)turn tilt:(double)tilt {
    _camera.eulerAngles = SCNVector3Make(tilt, turn, 0);
}

- (void)show {
    std::unordered_map<std::uint32_t, SCNNode*> kept;
    for (const auto& seen : _playground->look()) {
        const auto id = static_cast<std::uint32_t>(seen.body);
        auto* node = _nodes[id];
        if (node == nil) {
            node = [SCNNode nodeWithGeometry:shape_of(seen.kind)];
            node.name = [NSString stringWithFormat:@"%u", id];
            [_planet addChildNode:node];
        }
        node.position = vector(seen.place);
        node.orientation = SCNVector4Make(seen.turn.x, seen.turn.y, seen.turn.z, seen.turn.w);
        kept[id] = node;
        _nodes.erase(id);
    }
    for (const auto& [id, node] : _nodes) {
        [node removeFromParentNode];
    }
    _nodes = std::move(kept);
}

@end
