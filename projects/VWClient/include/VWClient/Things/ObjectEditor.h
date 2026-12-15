#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWCollisionShapeMode) {
    VWCollisionShapeModeAutoMesh = 0,
    VWCollisionShapeModeBoundingBox = 1,
    VWCollisionShapeModeExplicitMesh = 2,
};

/// Live snapshot and actions for the in-world Object Edit Mode inspector (General, Physics, Contents).
@interface VWObjectEditor : NSObject

@property(readonly) uint64_t thingId;
@property(readonly) uint64_t revision;
@property(readonly) BOOL exists;
@property(readonly) BOOL isOwn;
@property(readonly) BOOL hasModel;
@property(readonly) BOOL meshBvhLoaded;
@property(readonly) NSString* name;
@property(readonly) NSString* ownerName;

@property(readonly) uint32_t vertices;
@property(readonly) uint32_t triangles;
@property(readonly) uint32_t physicsTriangles;
@property(readonly) uint32_t materials;
@property(readonly) uint32_t complexity;

@property(readonly) float posX;
@property(readonly) float posY;
@property(readonly) float posZ;
@property(readonly) float sizeX;
@property(readonly) float sizeY;
@property(readonly) float sizeZ;
@property(readonly) float yawDegrees;

@property(readonly) BOOL collisionsEnabled;
@property(readonly) BOOL physicsEnabled;
@property(readonly) BOOL interactable;
@property(readonly) VWCollisionShapeMode collisionShape;

- (void)setCollisionsEnabled:(BOOL)enabled physicsEnabled:(BOOL)physics;
- (void)setInteractable:(BOOL)interactable;
- (void)setCollisionShape:(VWCollisionShapeMode)mode;
- (void)applyTransformPosX:(float)px posY:(float)py posZ:(float)pz
                     sizeX:(float)sx sizeY:(float)sy sizeZ:(float)sz
                yawDegrees:(float)yaw;
- (void)startMove;
- (void)startTurn;
- (void)startResize;
- (void)removeObject;

@end

NS_ASSUME_NONNULL_END
