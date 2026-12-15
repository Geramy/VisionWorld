#include <VWClient/Things/ObjectEditorBridge.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClient/App/Visit.hpp>

#include <utility>

@implementation VWObjectEditor {
    std::shared_ptr<vw::client::ObjectEditLink> _link;
    std::shared_ptr<const vw::client::ObjectEditLink::View> _view;
}

- (instancetype)initWithLink:(std::shared_ptr<vw::client::ObjectEditLink>)link {
    if (self = [super init]) {
        _link = std::move(link);
        _view = _link ? _link->view() : std::make_shared<const vw::client::ObjectEditLink::View>();
    }
    return self;
}

- (uint64_t)thingId { return static_cast<uint64_t>(_view->thing); }
- (uint64_t)revision { return _view->revision; }
- (BOOL)exists { return _view->exists; }
- (BOOL)isOwn { return _view->is_own; }
- (BOOL)hasModel { return _view->has_model; }
- (BOOL)meshBvhLoaded { return _view->mesh_bvh_loaded; }
- (NSString*)name { return vw::client::app_text(_view->name); }
- (NSString*)ownerName { return vw::client::app_text(_view->owner_name); }

- (uint32_t)vertices { return _view->vertices; }
- (uint32_t)triangles { return _view->triangles; }
- (uint32_t)physicsTriangles { return _view->physics_triangles; }
- (uint32_t)materials { return _view->materials; }
- (uint32_t)complexity { return _view->complexity; }

- (float)posX { return _view->pos_x; }
- (float)posY { return _view->pos_y; }
- (float)posZ { return _view->pos_z; }
- (float)sizeX { return _view->size_x; }
- (float)sizeY { return _view->size_y; }
- (float)sizeZ { return _view->size_z; }
- (float)yawDegrees { return _view->yaw_deg; }

- (BOOL)collisionsEnabled { return _view->hold != vw::things::Hold::Phantom; }
- (BOOL)physicsEnabled { return _view->hold == vw::things::Hold::Loose; }
- (BOOL)interactable { return _view->interactable; }
- (VWCollisionShapeMode)collisionShape {
    return static_cast<VWCollisionShapeMode>(_view->collision);
}

- (void)setCollisionsEnabled:(BOOL)enabled physicsEnabled:(BOOL)physics {
    if (!_link || !_view->exists) { return; }
    const auto hold = !enabled ? vw::things::Hold::Phantom
                               : (physics ? vw::things::Hold::Loose : vw::things::Hold::Fixed);
    _link->send(vw::client::ObjectEditLink::SetHold{_view->thing, hold});
}

- (void)setInteractable:(BOOL)interactable {
    if (!_link || !_view->exists) { return; }
    _link->send(vw::client::ObjectEditLink::SetInteractable{_view->thing, interactable != NO});
}

- (void)setCollisionShape:(VWCollisionShapeMode)mode {
    if (!_link || !_view->exists) { return; }
    _link->send(vw::client::ObjectEditLink::SetCollision{
        _view->thing, static_cast<vw::things::CollisionShape>(mode)});
}

- (void)applyTransformPosX:(float)px posY:(float)py posZ:(float)pz
                     sizeX:(float)sx sizeY:(float)sy sizeZ:(float)sz
                yawDegrees:(float)yaw {
    if (!_link || !_view->exists) { return; }
    _link->send(vw::client::ObjectEditLink::SetTransform{
        _view->thing, px, py, pz, sx, sy, sz, yaw});
}

- (void)startMove {
    if (!_link || !_view->exists) { return; }
    _link->send(vw::client::ObjectEditLink::StartGrip{_view->thing, vw::client::GripWay::Move});
}

- (void)startTurn {
    if (!_link || !_view->exists) { return; }
    _link->send(vw::client::ObjectEditLink::StartGrip{_view->thing, vw::client::GripWay::Turn});
}

- (void)startResize {
    if (!_link || !_view->exists) { return; }
    _link->send(vw::client::ObjectEditLink::StartGrip{_view->thing, vw::client::GripWay::Size});
}

- (void)removeObject {
    if (!_link || !_view->exists) { return; }
    _link->send(vw::client::ObjectEditLink::Remove{_view->thing});
}

@end

@implementation VWWorldEngine (ObjectEditing)

- (VWObjectEditor*)objectEditor {
    const auto visit = [self visit];
    auto link = visit && visit->options ? visit->options->link().object_edit : nullptr;
    return [[VWObjectEditor alloc] initWithLink:std::move(link)];
}

@end
