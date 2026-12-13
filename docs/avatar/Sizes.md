# Sizes and budgets

## How different a body may be

The check accepts bodies inside these limits. A giant or a mouse is not made in the file: people set their size in the world.

<!-- table: limits -->

| What | Allowed |
| --- | --- |
| Height of the body | 1.2 to 2.3 m |
| Length of each part | 60% to 160% of the template |
| Direction of a bone | up to 15 degrees from the template |
| Lowest point | within 2 cm of the ground |
| Points of the neck ring | within 0.5 mm |
| Attachment points | within 25 cm of their place on the body |

<!-- end -->

## Versions for each distance

Our own eight people keep to these numbers. What they cost was measured on a Mac, see [Making it fast](../create/Fast.md#versions-for-each-distance), but not on a headset yet, so the numbers may change.

"Largest picture" is what the file may have. `pack_people.py` brings every picture down to at most 1024 x 1024 today, and cuts it to the part that is used.

<!-- table: levels -->

| Version | Mesh names | Used | Triangles, all meshes together | Largest picture | Bones | Face shapes |
| --- | --- | --- | --- | --- | --- | --- |
| near | `Head`, `Body` | up to 2.5 m | 30,000 | 2048 x 2048 | 65 | 52 |
| middle | `Head_LOD1`, `Body_LOD1` | up to 6 m | 8,000 | 1024 x 1024 | 65 | 15 |
| halfway | `Head_LOD2`, `Body_LOD2` | up to 12 m | 3,400 | 1024 x 1024 | 65 | 15 |
| far | `Head_LOD3`, `Body_LOD3` | up to 25 m | 1,500 | 256 x 256 | 22 | 0 |
| remote | `Head_LOD4`, `Body_LOD4` | up to 40 m | 750 | 256 x 256 | 22 | 0 |
| horizon | `Head_LOD5`, `Body_LOD5` | further | 300 | none, colors of the points | 13 | 0 |

<!-- end -->

The distances are for a person of life size in the middle of a headset's view, with 32 pixels for each degree. What counts is how many pixels a triangle covers: on a screen with fewer pixels the simpler versions begin nearer, and a giant is drawn finely from further away. When many people are in view, only the nearest have the finer versions. From one version to the next takes 0.2 seconds, in which both are drawn and share the pixels. `DetailLevel` and `Crowd` decide this.

<!-- table: budgets -->

| What | At most |
| --- | --- |
| Bones that move one point | 4 |
| Size of the .glb file | 20 MB |

<!-- end -->

iPhone and iPad keep pictures of at most 1024 x 1024 in memory, the headset and the Mac up to 2048 x 2048. `pack_people.py` writes the larger size of a color into a file of its own, `NAME-2048.ktx`, if your picture has that much.

Only the first version is needed. Without the others a body may be left out of a big crowd. Put all of them into one file. `Body_LOD5` has no picture; its points carry the colors.

The simple versions use fewer bones and face shapes. Give the weights of the others to their parents.

<!-- table: level-names -->

- **middle**, face shapes: `eyeBlinkLeft`, `eyeBlinkRight`, `jawOpen`, `mouthClose`, `mouthFunnel`, `mouthPucker`, `mouthSmileLeft`, `mouthSmileRight`, `mouthFrownLeft`, `mouthFrownRight`, `browDownLeft`, `browDownRight`, `browInnerUp`, `browOuterUpLeft`, `browOuterUpRight`
- **far**, bones: `hips`, `spine`, `chest`, `upperChest`, `neck`, `head`, `leftShoulder`, `rightShoulder`, `leftUpperArm`, `rightUpperArm`, `leftLowerArm`, `rightLowerArm`, `leftHand`, `rightHand`, `leftUpperLeg`, `rightUpperLeg`, `leftLowerLeg`, `rightLowerLeg`, `leftFoot`, `rightFoot`, `leftToes`, `rightToes`
- **horizon**, bones: `hips`, `chest`, `head`, `leftUpperArm`, `rightUpperArm`, `leftLowerArm`, `rightLowerArm`, `leftUpperLeg`, `rightUpperLeg`, `leftLowerLeg`, `rightLowerLeg`, `leftFoot`, `rightFoot`

<!-- end -->

## What only those see who stand close

The two nearest people within 1.6 m are drawn with more care, and so are your own hands. It comes softly while somebody walks up, and is left out while many pictures are ready too late (`SpareTime.hpp`).

- **Skin**: pores, fine lines and a little more or less blood, from one small picture that the app makes when it starts and repeats every 4.5 cm. It knows from the `uv` of your body how large the pores must be.
- **Eyes**: the iris lies behind a clear front, and the upper lid shades it.
- **Hair**: the ends of the strands fade out instead of being cut.

Pictures of faces get pores, small spots and uneven blood already in `pack_people.py` (`packing/fine_skin.py`), least where your picture has such detail itself.

None of it changes the mean color of somebody.

## Sliders

People change their body with these sliders, each from -1 to 1. The last column names the form of MakeHuman that does the same, for making bodies with it. `tools/avatar/people/sliders.json` has both ends, and how strong they are.

A look counts from a ready person: with all sliders at 0 somebody stays as they were made. `height` is a factor of 0.83 to 1.17, so short people stay shorter than tall ones at the same slider.

`make_people.py` works out what each slider does to the skin, the hair and all clothes of a person and puts it beside the `.glb` as `.slides.npz`. Cloth under other cloth, and skin under hair, keep their distance to what lies on them. `pack_people.py` turns it into a small `.vwform` file beside the `.vwperson`. The app reads both and builds the changed person from them, see `FormFile.hpp` in VWClientCore. A body without `.slides.npz` works as before, but only as it is: none of its sliders do anything.

<!-- table: sliders -->

| Slider | From | To | What it does | MakeHuman form at the high end |
| --- | --- | --- | --- | --- |
| `height` | short | tall | The whole body, from 1.45 to 2.05 m | length of bones only |
| `masculine` | feminine | masculine | The form of the whole body and face | `gender`, 0 to 1 |
| `age` | young adult | old | Skin folds and posture; everybody is grown up | `age`, 0.5 to 1 |
| `weight` | thin | heavy | Fat on the whole body and face | `weight`, 0 to 1, `measure-waist-circ-incr`, `measure-hips-circ-incr`, `*-upperarm-fat-incr`, `*-lowerarm-fat-incr`, `*-upperleg-fat-incr`, `*-lowerleg-fat-incr`, `head-fat-incr`, `measure-neck-circ-incr`, `stomach-tone-decr` |
| `muscle` | slim | muscular | Muscles on the whole body | `muscle`, 0 to 1 |
| `head_size` | small | large | The whole head | length of bones only |
| `neck_length` | short | long | The neck | length of bones only |
| `neck_width` | thin | thick | The neck, on both sides of the seam | `neck-scale-horiz-incr`, `neck-scale-depth-incr` |
| `torso_length` | short | long | The spine | length of bones only |
| `shoulder_width` | narrow | wide | The collarbones | `measure-shoulder-dist-incr` |
| `chest_size` | flat | deep | The rib cage | `torso-scale-depth-incr`, `measure-underbust-circ-incr` |
| `breast_size` | flat | large | The breasts | `cup`, 0 to 1 |
| `breast_height` | low | high | Where the breasts sit | `breast-trans-up` |
| `belly` | flat | round | The belly | `stomach-pregnant-incr` |
| `waist_width` | narrow | wide | The waist | `measure-waist-circ-incr` |
| `hip_width` | narrow | wide | The pelvis | `hip-scale-horiz-incr` |
| `butt_size` | flat | large | The buttocks | `buttocks-volume-incr` |
| `arm_length` | short | long | Upper arms and forearms | length of bones only |
| `arm_width` | thin | thick | Upper arms and forearms | `*-upperarm-scale-depth-incr`, `*-upperarm-scale-vert-incr`, `*-lowerarm-scale-depth-incr`, `*-lowerarm-scale-vert-incr` |
| `hand_size` | small | large | Hands and fingers | length of bones only |
| `leg_length` | short | long | Thighs and lower legs | length of bones only |
| `thigh_width` | thin | thick | The thighs | `measure-thigh-circ-incr` |
| `calf_width` | thin | thick | The lower legs | `measure-calf-circ-incr` |
| `foot_size` | small | large | The feet | length of bones only |
| `face_width` | narrow | wide | The whole face | `head-scale-horiz-incr` |
| `face_length` | short | long | The whole face | `head-scale-vert-incr` |
| `face_fullness` | thin | full | The cheeks | `head-fat-incr`, `*-cheek-volume-incr` |
| `forehead_height` | low | high | The forehead | `forehead-scale-vert-incr` |
| `brow_height` | low | high | The eyebrows | `eyebrows-trans-up` |
| `brow_angle` | inner ends down | inner ends up | The eyebrows | `eyebrows-angle-up` |
| `eye_size` | small | large | The eyes; the eyeballs stay the same | `*-eye-scale-incr` |
| `eye_spacing` | close | apart | The distance of the eyes | `*-eye-trans-out` |
| `eye_height` | low | high | Where the eyes sit | `*-eye-trans-up` |
| `eye_tilt` | outer corner down | outer corner up | The corners of the eyes | `*-eye-corner2-up` |
| `eyelid_fold` | open | covered | The fold over the upper lid | `*-eye-eyefold-down` |
| `nose_width` | narrow | wide | The nose | `nose-scale-horiz-incr` |
| `nose_length` | short | long | The nose | `nose-scale-vert-incr` |
| `nose_depth` | flat | far out | The nose | `nose-scale-depth-incr` |
| `nose_bridge` | hollow | humped | The ridge of the nose | `nose-hump-incr` |
| `nose_tip` | down | up | The tip of the nose | `nose-point-up` |
| `nostril_width` | narrow | wide | The sides of the nose | `nose-flaring-incr` |
| `cheekbones` | flat | strong | The bones below the eyes | `*-cheek-bones-incr` |
| `mouth_width` | narrow | wide | The mouth | `mouth-scale-horiz-incr` |
| `mouth_height` | low | high | Where the mouth sits | `mouth-trans-up` |
| `upper_lip` | thin | full | The upper lip | `mouth-upperlip-volume-incr` |
| `lower_lip` | thin | full | The lower lip | `mouth-lowerlip-volume-incr` |
| `jaw_width` | narrow | wide | The corners of the jaw | `chin-bones-incr` |
| `chin_length` | short | long | The chin | `chin-height-incr` |
| `chin_width` | pointed | wide | The chin | `chin-width-incr` |
| `chin_depth` | back | forward | The chin | `chin-prominent-incr` |
| `ear_size` | small | large | The ears | `*-ear-scale-incr` |
| `ear_angle` | flat | standing out | The ears | `*-ear-wing-incr` |

<!-- end -->
