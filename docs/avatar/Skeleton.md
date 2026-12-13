# The skeleton

Every person in Vision World has the same skeleton: the same bones with the same names. So every body, head, hat and movement fits every other one.

New here? Begin with [Make a whole avatar](../create/Avatars.md). These pages are the reference behind it.

- [MakeABody.md](MakeABody.md): a body, step by step in Blender
- [MakeAHead.md](MakeAHead.md): a head for any body
- [FaceShapes.md](FaceShapes.md): the 52 movements of the face
- [AttachThings.md](AttachThings.md): hats, glasses, tools and the names of the points
- [Hands.md](Hands.md): the hands, and how ARKit's joints map to them
- [Sizes.md](Sizes.md): limits, versions for each distance, sliders
- [Checking.md](Checking.md): check your file, and what each message means
- [Sources.md](Sources.md): what the template and the eight people were made from
- [Wardrobe.md](Wardrobe.md): how our own clothes are cut, sewn and added

`tools/avatar/skeleton.json` is the only place where all of this is written down. The tables on these pages come from it.

![The bones of the body](pictures/bones-body.jpg)

## What is tracked and what is estimated

The headset knows where the head is, and the hands while its cameras see them. Everything else is worked out from those. Make a body that still looks right when the elbows, the spine and the legs are a guess.

<!-- table: parts -->

| Part | Where it comes from | Note |
| --- | --- | --- |
| Head | tracked | Place and direction of the headset, always known |
| Face, eyes and jaw | estimated | From the Persona video or the voice; never from where the wearer looks |
| Spine and neck | estimated | From the head and the hands |
| Left arm | estimated | The elbow comes with the hand while it is seen; the shoulder is estimated |
| Right arm | estimated | The elbow comes with the hand while it is seen; the shoulder is estimated |
| Left hand | tracked while seen | All joints, while the cameras see the hand and the wearer allows it |
| Right hand | tracked while seen | All joints, while the cameras see the hand and the wearer allows it |
| Left leg | estimated | From walking and the height of the head |
| Right leg | estimated | From walking and the height of the head |

<!-- end -->

The eyes of an avatar never show where the wearer really looks. Apps do not get that from the headset.

## The rest pose, exactly

This is what you need to bring movements or bodies over from somewhere else.

- **Axes:** x points to the person's own left, y up, z forward, out of the chest. Right-handed, in metres. These are the axes of glTF 2.0 and VRM 1.0. In Blender the same body looks along -Y with Z up: (x, y, z) here is (x, -z, y) there.
- **Origin:** on the ground, between the feet, below the hips.
- **Pose:** the T-pose of VRM 1.0. The arms point straight out to the sides, the palms face down, the fingers are straight. The thumbs point forward and out, 45 degrees between the two. The legs are straight and the feet point forward.
- **Bones have no turn of their own.** In the rest pose the axes of every bone are those of the body. A turn of nothing at every bone is the rest pose.
- **A turn** is measured against the parent bone, in the axes of the body. The turn of a bone in the world is the turn of its parent times its own. A positive turn around an axis goes counter-clockwise when the axis points at you. So a positive turn around x bends the head forward and swings a leg back.
- **The place of the hips** is measured in leg lengths, so that a movement fits people of every size. (0, 1, 0) is standing.

Your own file may use bones with other axes, such as Blender's, which point along the bone. Only the places of the joints and the weights count.

### From another skeleton with the same bones

Take the turn of each bone in the world, in the axes above: `W` in the pose, and `R` in the other skeleton's own rest pose. If that rest pose is a T-pose as well:

```
N = W * inverse(R)
turn = inverse(N of the parent) * N
```

With another rest pose, such as arms hanging down at 45 degrees, first pose the other skeleton into the T-pose, and use that as `R`.

### From points only, such as the iPhone's 3D body pose

Apple's Vision framework (`VNDetectHumanBodyPose3DRequest`) finds 17 joints. They give directions, but no roll: nobody can tell from two points how far a forearm is turned.

| Vision joint | Bone that starts there |
| --- | --- |
| `Root` | `hips` |
| `Spine` | `chest` |
| `CenterShoulder` | `neck` |
| `CenterHead`, `TopHead` | `head`, its direction |
| `LeftShoulder`, `LeftElbow`, `LeftWrist` | `leftUpperArm`, `leftLowerArm`, `leftHand` |
| `LeftHip`, `LeftKnee`, `LeftAnkle` | `leftUpperLeg`, `leftLowerLeg`, `leftFoot` |
| the same on the right | the same on the right |

The joint names were read in Apple's header files. Nobody has tried the conversion yet, and how `Spine` and `CenterShoulder` fit our bones has to be measured on a recording.

1. Turn the points into the axes above.
2. Hips: x from `RightHip` to `LeftHip`, y from `Root` to `Spine`, made perpendicular to x, z from both. Chest: the same with the shoulders.
3. Every other bone: the smallest turn that brings its direction in the rest pose to the direction between its two joints, starting from its parent. For elbows and knees use the plane of the three joints, so that they bend the right way.
4. Hands, fingers, face and feet stay at rest, or come from another source.

## All bones

"Needed" bones must be in every body. The others may be left out, then that part does not move by itself. The names are those of VRM 1.0. Those without a mark in that column are ours: ARKit knows them, VRM does not.

The Mixamo names are the ones commonly found in Mixamo files, with `mixamorig:` in front. Adobe publishes no list, so they are not from a specification.

<!-- table: bones -->

| Bone | Parent | Place in the rest pose (x y z) | Needed | VRM 1.0 | Mixamo |
| --- | --- | --- | --- | --- | --- |
| `hips` |  | 0.0000 0.9234 0.0000 | yes | yes | Hips |
| `spine` | `hips` | 0.0000 1.0073 -0.0408 | yes | yes | Spine |
| `chest` | `spine` | 0.0000 1.1560 -0.0227 | yes | yes | Spine1 |
| `upperChest` | `chest` | 0.0000 1.3074 -0.0336 | yes | yes | Spine2 |
| `neck` | `upperChest` | 0.0000 1.4915 -0.0085 | yes | yes | Neck |
| `head` | `neck` | 0.0000 1.5977 0.0327 | yes | yes | Head |
| `leftEye` | `head` | 0.0304 1.6384 0.1103 | yes | yes |  |
| `rightEye` | `head` | -0.0304 1.6384 0.1103 | yes | yes |  |
| `jaw` | `head` | 0.0000 1.5862 0.0565 |  | yes |  |
| `leftShoulder` | `upperChest` | 0.0239 1.4167 0.0089 | yes | yes | LeftShoulder |
| `leftUpperArm` | `leftShoulder` | 0.1789 1.3928 0.0064 | yes | yes | LeftArm |
| `leftLowerArm` | `leftUpperArm` | 0.4337 1.3928 0.0064 | yes | yes | LeftForeArm |
| `leftLowerArmTwist` | `leftLowerArm` | 0.5592 1.3928 0.0064 |  |  |  |
| `leftHand` | `leftLowerArm` | 0.6847 1.3928 0.0064 | yes | yes | LeftHand |
| `leftThumbMetacarpal` | `leftHand` | 0.7238 1.3892 0.0320 | yes | yes | LeftHandThumb1 |
| `leftThumbProximal` | `leftThumbMetacarpal` | 0.7467 1.3892 0.0550 | yes | yes | LeftHandThumb2 |
| `leftThumbDistal` | `leftThumbProximal` | 0.7737 1.3892 0.0819 | yes | yes | LeftHandThumb3 |
| `leftIndexMetacarpal` | `leftHand` | 0.7108 1.3917 0.0130 |  |  |  |
| `leftIndexProximal` | `leftIndexMetacarpal` | 0.7932 1.3879 0.0338 | yes | yes | LeftHandIndex1 |
| `leftIndexIntermediate` | `leftIndexProximal` | 0.8203 1.3879 0.0338 | yes | yes | LeftHandIndex2 |
| `leftIndexDistal` | `leftIndexIntermediate` | 0.8446 1.3879 0.0338 | yes | yes | LeftHandIndex3 |
| `leftMiddleMetacarpal` | `leftHand` | 0.7105 1.3928 0.0064 |  |  |  |
| `leftMiddleProximal` | `leftMiddleMetacarpal` | 0.7923 1.3928 0.0064 | yes | yes | LeftHandMiddle1 |
| `leftMiddleIntermediate` | `leftMiddleProximal` | 0.8279 1.3928 0.0064 | yes | yes | LeftHandMiddle2 |
| `leftMiddleDistal` | `leftMiddleIntermediate` | 0.8569 1.3928 0.0064 | yes | yes | LeftHandMiddle3 |
| `leftRingMetacarpal` | `leftHand` | 0.7091 1.3929 0.0015 |  |  |  |
| `leftRingProximal` | `leftRingMetacarpal` | 0.7863 1.3931 -0.0139 | yes | yes | LeftHandRing1 |
| `leftRingIntermediate` | `leftRingProximal` | 0.8175 1.3931 -0.0139 | yes | yes | LeftHandRing2 |
| `leftRingDistal` | `leftRingIntermediate` | 0.8436 1.3931 -0.0139 | yes | yes | LeftHandRing3 |
| `leftLittleMetacarpal` | `leftHand` | 0.7067 1.3917 -0.0031 |  |  |  |
| `leftLittleProximal` | `leftLittleMetacarpal` | 0.7763 1.3879 -0.0333 | yes | yes | LeftHandPinky1 |
| `leftLittleIntermediate` | `leftLittleProximal` | 0.7987 1.3879 -0.0333 | yes | yes | LeftHandPinky2 |
| `leftLittleDistal` | `leftLittleIntermediate` | 0.8151 1.3879 -0.0333 | yes | yes | LeftHandPinky3 |
| `rightShoulder` | `upperChest` | -0.0239 1.4167 0.0089 | yes | yes | RightShoulder |
| `rightUpperArm` | `rightShoulder` | -0.1789 1.3928 0.0064 | yes | yes | RightArm |
| `rightLowerArm` | `rightUpperArm` | -0.4337 1.3928 0.0064 | yes | yes | RightForeArm |
| `rightLowerArmTwist` | `rightLowerArm` | -0.5592 1.3928 0.0064 |  |  |  |
| `rightHand` | `rightLowerArm` | -0.6847 1.3928 0.0064 | yes | yes | RightHand |
| `rightThumbMetacarpal` | `rightHand` | -0.7238 1.3892 0.0320 | yes | yes | RightHandThumb1 |
| `rightThumbProximal` | `rightThumbMetacarpal` | -0.7467 1.3892 0.0550 | yes | yes | RightHandThumb2 |
| `rightThumbDistal` | `rightThumbProximal` | -0.7737 1.3892 0.0819 | yes | yes | RightHandThumb3 |
| `rightIndexMetacarpal` | `rightHand` | -0.7108 1.3917 0.0130 |  |  |  |
| `rightIndexProximal` | `rightIndexMetacarpal` | -0.7932 1.3879 0.0338 | yes | yes | RightHandIndex1 |
| `rightIndexIntermediate` | `rightIndexProximal` | -0.8203 1.3879 0.0338 | yes | yes | RightHandIndex2 |
| `rightIndexDistal` | `rightIndexIntermediate` | -0.8446 1.3879 0.0338 | yes | yes | RightHandIndex3 |
| `rightMiddleMetacarpal` | `rightHand` | -0.7105 1.3928 0.0064 |  |  |  |
| `rightMiddleProximal` | `rightMiddleMetacarpal` | -0.7923 1.3928 0.0064 | yes | yes | RightHandMiddle1 |
| `rightMiddleIntermediate` | `rightMiddleProximal` | -0.8279 1.3928 0.0064 | yes | yes | RightHandMiddle2 |
| `rightMiddleDistal` | `rightMiddleIntermediate` | -0.8569 1.3928 0.0064 | yes | yes | RightHandMiddle3 |
| `rightRingMetacarpal` | `rightHand` | -0.7091 1.3929 0.0015 |  |  |  |
| `rightRingProximal` | `rightRingMetacarpal` | -0.7863 1.3931 -0.0139 | yes | yes | RightHandRing1 |
| `rightRingIntermediate` | `rightRingProximal` | -0.8175 1.3931 -0.0139 | yes | yes | RightHandRing2 |
| `rightRingDistal` | `rightRingIntermediate` | -0.8436 1.3931 -0.0139 | yes | yes | RightHandRing3 |
| `rightLittleMetacarpal` | `rightHand` | -0.7067 1.3917 -0.0031 |  |  |  |
| `rightLittleProximal` | `rightLittleMetacarpal` | -0.7763 1.3879 -0.0333 | yes | yes | RightHandPinky1 |
| `rightLittleIntermediate` | `rightLittleProximal` | -0.7987 1.3879 -0.0333 | yes | yes | RightHandPinky2 |
| `rightLittleDistal` | `rightLittleIntermediate` | -0.8151 1.3879 -0.0333 | yes | yes | RightHandPinky3 |
| `leftUpperLeg` | `hips` | 0.1067 0.9149 -0.0087 | yes | yes | LeftUpLeg |
| `leftLowerLeg` | `leftUpperLeg` | 0.1067 0.5013 0.0256 | yes | yes | LeftLeg |
| `leftFoot` | `leftLowerLeg` | 0.1067 0.0728 0.0101 | yes | yes | LeftFoot |
| `leftToes` | `leftFoot` | 0.1067 0.0094 0.1331 | yes | yes | LeftToeBase |
| `rightUpperLeg` | `hips` | -0.1067 0.9149 -0.0087 | yes | yes | RightUpLeg |
| `rightLowerLeg` | `rightUpperLeg` | -0.1067 0.5013 0.0256 | yes | yes | RightLeg |
| `rightFoot` | `rightLowerLeg` | -0.1067 0.0728 0.0101 | yes | yes | RightFoot |
| `rightToes` | `rightFoot` | -0.1067 0.0094 0.1331 | yes | yes | RightToeBase |

<!-- end -->

## Helpers for skirts

Two legs cannot carry a skirt: at a wide step, the front thigh cuts through cloth that hangs between both. So a body with a skirt may have four more bones. All four hang on `hips`, and you never pose them: the app works them out from the legs.

| Bone | Place at rest | What it does |
| --- | --- | --- |
| `skirtFront` | between the two `UpperLeg` | Goes with the leg that is further in front |
| `skirtBack` | between the two `UpperLeg` | Goes with the leg that is further behind |
| `skirtFrontLow` | between the two `LowerLeg` | The front below the knees |
| `skirtBackLow` | between the two `LowerLeg` | The back below the knees |

Give the middle of the front to `skirtFront` and the middle of the back to `skirtBack`. Towards each side, go over evenly to the leg of that side. `tools/avatar/people/skirts.py` does this. Have all four or none.

## Versions

This is version 1. After it, names and their meaning never change, and nothing is taken away. Later versions only add. So a body made today keeps working.

## Standards

- [VRM 1.0, humanoid](https://github.com/vrm-c/vrm-specification/blob/master/specification/VRMC_vrm-1.0/humanoid.md) and its T-pose
- [glTF 2.0](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html): skins, weights and shape keys
- ARKit: the header files `ARFaceAnchor.h` (face shapes) and `hand_skeleton.h` (hand joints) of Apple's SDKs
