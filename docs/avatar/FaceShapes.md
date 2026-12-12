# Face shapes

The face moves with the 52 shapes of ARKit, with ARKit's names. Each is a shape key in Blender and goes from 0, at rest, to 1. "Left" is always the person's own left.

Pictures and tables show the template, each shape at 1. **Rough** marks shapes that came out weak or ugly there. That was judged by eye. Better ones are welcome, with the same names.

A face without some of them works, with less expression. Far away only a few are used, see [Sizes.md](Sizes.md).

## Eyes

![Shapes of the eyes](pictures/shapes-eyes.jpg)

<!-- table: shapes-eyes -->

| Name | What it does | In the template |
| --- | --- | --- |
| `eyeBlinkLeft` | The left eye closes | good |
| `eyeBlinkRight` | The right eye closes | good |
| `eyeLookDownLeft` | The left eyelids follow the eye as it looks down | good |
| `eyeLookDownRight` | The right eyelids follow the eye as it looks down | good |
| `eyeLookInLeft` | The left eyelids follow the eye as it looks to the nose | good |
| `eyeLookInRight` | The right eyelids follow the eye as it looks to the nose | good |
| `eyeLookOutLeft` | The left eyelids follow the eye as it looks away from the nose | good |
| `eyeLookOutRight` | The right eyelids follow the eye as it looks away from the nose | good |
| `eyeLookUpLeft` | The left eyelids follow the eye as it looks up | good |
| `eyeLookUpRight` | The right eyelids follow the eye as it looks up | good |
| `eyeSquintLeft` | The skin around the left eye tightens | good |
| `eyeSquintRight` | The skin around the right eye tightens | good |
| `eyeWideLeft` | The left eye opens wide | good |
| `eyeWideRight` | The right eye opens wide | good |

<!-- end -->

## Brows, cheeks and nose

![Shapes of brows, cheeks and nose](pictures/shapes-brows-cheeks-nose.jpg)

<!-- table: shapes-brows -->

| Name | What it does | In the template |
| --- | --- | --- |
| `browDownLeft` | The left eyebrow goes down | good |
| `browDownRight` | The right eyebrow goes down | good |
| `browInnerUp` | The inner ends of both eyebrows go up | good |
| `browOuterUpLeft` | The outer end of the left eyebrow goes up | good |
| `browOuterUpRight` | The outer end of the right eyebrow goes up | good |
| `cheekPuff` | Both cheeks fill with air | rough. A hard edge along the jaw |
| `cheekSquintLeft` | The left cheek goes up below the eye | rough. Weak |
| `cheekSquintRight` | The right cheek goes up below the eye | rough. Weak |
| `noseSneerLeft` | The left side of the nose wrinkles up | rough. Weak |
| `noseSneerRight` | The right side of the nose wrinkles up | rough. Weak |

<!-- end -->

## Jaw and tongue

![Shapes of jaw and tongue](pictures/shapes-jaw-tongue.jpg)

<!-- table: shapes-jaw -->

| Name | What it does | In the template |
| --- | --- | --- |
| `jawForward` | The lower jaw moves forward | good |
| `jawLeft` | The lower jaw moves to the person's left | good |
| `jawRight` | The lower jaw moves to the person's right | good |
| `jawOpen` | The lower jaw opens; the lips go with it | good |
| `tongueOut` | The tongue comes out of the mouth | Only together with jawOpen, or it comes through the lip |

<!-- end -->

## Mouth

![Shapes of the mouth](pictures/shapes-mouth.jpg)

<!-- table: shapes-mouth -->

| Name | What it does | In the template |
| --- | --- | --- |
| `mouthClose` | The lips stay together while the jaw is open; only used with jawOpen | Only together with jawOpen, at the same strength |
| `mouthFunnel` | The lips open into a round O | rough. The lips pinch; better below 0.7 |
| `mouthPucker` | The closed lips come together as for a kiss | good |
| `mouthLeft` | Both lips move to the person's left | good |
| `mouthRight` | Both lips move to the person's right | good |
| `mouthSmileLeft` | The left corner of the mouth goes up | rough. A crease beside the mouth; better below 0.8 |
| `mouthSmileRight` | The right corner of the mouth goes up | rough. A crease beside the mouth; better below 0.8 |
| `mouthFrownLeft` | The left corner of the mouth goes down | good |
| `mouthFrownRight` | The right corner of the mouth goes down | good |
| `mouthDimpleLeft` | The left corner of the mouth is pulled back | rough. Weak |
| `mouthDimpleRight` | The right corner of the mouth is pulled back | rough. Weak |
| `mouthStretchLeft` | The left corner of the mouth is pulled outwards | good |
| `mouthStretchRight` | The right corner of the mouth is pulled outwards | good |
| `mouthRollLower` | The lower lip rolls into the mouth | good |
| `mouthRollUpper` | The upper lip rolls into the mouth | good |
| `mouthShrugLower` | The lower lip is pushed out and up | good |
| `mouthShrugUpper` | The upper lip is pushed out and up | good |
| `mouthPressLeft` | The lips are pressed together on the left side | good |
| `mouthPressRight` | The lips are pressed together on the right side | good |
| `mouthLowerDownLeft` | The lower lip goes down on the left side | good |
| `mouthLowerDownRight` | The lower lip goes down on the right side | good |
| `mouthUpperUpLeft` | The upper lip goes up on the left side | good |
| `mouthUpperUpRight` | The upper lip goes up on the right side | good |

<!-- end -->

In the pictures `mouthClose` is shown with `jawOpen` at 1 and `tongueOut` with `jawOpen` at 0.5, because they only make sense together.

## Eyes and teeth move with bones

The eyeballs, the teeth and the tongue are not bent by shape keys. These shapes also turn or move a bone, and the bone takes them along. The skin around them still needs its shape key.

<!-- table: drives -->

| Face shape | Bone | Turn | Move (mm) |
| --- | --- | --- | --- |
| `jawOpen` | `jaw` | 24.4 degrees around +x |  |
| `jawForward` | `jaw` |  | 0.0 -1.6 8.7 |
| `jawLeft` | `jaw` |  | 6.9 -0.8 4.5 |
| `jawRight` | `jaw` |  | -6.9 -0.8 4.5 |
| `eyeLookUpLeft` | `leftEye` | 18 degrees around -x |  |
| `eyeLookDownLeft` | `leftEye` | 20 degrees around +x |  |
| `eyeLookInLeft` | `leftEye` | 25 degrees around -y |  |
| `eyeLookOutLeft` | `leftEye` | 25 degrees around +y |  |
| `eyeLookUpRight` | `rightEye` | 18 degrees around -x |  |
| `eyeLookDownRight` | `rightEye` | 20 degrees around +x |  |
| `eyeLookInRight` | `rightEye` | 25 degrees around +y |  |
| `eyeLookOutRight` | `rightEye` | 25 degrees around -y |  |

<!-- end -->
