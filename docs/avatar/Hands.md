# Hands

The headset tracks the hands exactly, so they are the most honest part of an avatar. All their joints move while the cameras see the hand.

![The bones of the left hand](pictures/bones-hand.jpg)

## ARKit's joints

ARKit has 27 joints for each hand. The five tips need no bone, because nothing moves after them. They are attachment points instead, such as `left_index_tip`. The other 22 map to bones like this, on the right hand with `right` in place of `left`:

<!-- table: hands -->

| ARKit joint | Bone, left hand |
| --- | --- |
| `forearm_arm` | `leftLowerArm` |
| `forearm_wrist` | `leftLowerArmTwist` |
| `wrist` | `leftHand` |
| `thumb_knuckle` | `leftThumbMetacarpal` |
| `thumb_intermediate_base` | `leftThumbProximal` |
| `thumb_intermediate_tip` | `leftThumbDistal` |
| `index_finger_metacarpal` | `leftIndexMetacarpal` |
| `index_finger_knuckle` | `leftIndexProximal` |
| `index_finger_intermediate_base` | `leftIndexIntermediate` |
| `index_finger_intermediate_tip` | `leftIndexDistal` |
| `middle_finger_metacarpal` | `leftMiddleMetacarpal` |
| `middle_finger_knuckle` | `leftMiddleProximal` |
| `middle_finger_intermediate_base` | `leftMiddleIntermediate` |
| `middle_finger_intermediate_tip` | `leftMiddleDistal` |
| `ring_finger_metacarpal` | `leftRingMetacarpal` |
| `ring_finger_knuckle` | `leftRingProximal` |
| `ring_finger_intermediate_base` | `leftRingIntermediate` |
| `ring_finger_intermediate_tip` | `leftRingDistal` |
| `little_finger_metacarpal` | `leftLittleMetacarpal` |
| `little_finger_knuckle` | `leftLittleProximal` |
| `little_finger_intermediate_base` | `leftLittleIntermediate` |
| `little_finger_intermediate_tip` | `leftLittleDistal` |

<!-- end -->

ARKit's joints have axes of their own. How they are turned against ours could not be read without a headset: in the simulator all of ARKit's joints lie at zero. Until it has been measured, work with the places of the joints and not with their turns.

## Making hands

- Keep the fingers straight and apart, with the palm down. The thumb points 45 degrees forward.
- Each joint lies in the middle of the finger, below the crease of the skin.
- `leftLowerArmTwist` carries the skin near the wrist. It turns with the hand, so that the forearm does not wring like a towel. Let the weights change slowly from `leftLowerArm` to `leftLowerArmTwist`.
- The four bones in the palm (`leftIndexMetacarpal` and so on) may be left out. VRM files do not have them.
- Test a fist. The palm must not come through the back of the hand.
