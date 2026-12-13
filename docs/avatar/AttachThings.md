# Attach things

Hats, glasses, watches and tools hang on named points. Every body has the same points, so a hat fits everybody. The names are also the ones that scripts use: `object:attachTo(player, "head_top")`.

The names and places are final. Hanging things of your own on them is not built yet; this page says how it will work. Our own hats and glasses are worn already, but as clothes that follow the head.

Everybody sees what hangs on a body point. Points of the HUD, such as `top_left`, are something else: only the wearer sees what is there, and others never do.

![Points on the front](pictures/points-front.jpg)

![Points on the head](pictures/points-head.jpg)

![Points on the hand](pictures/points-hand.jpg)

![Points on the back](pictures/points-back.jpg)

The right hand has the same points as the left one. `name_tag` is not in the pictures: it floats 20 cm above `head_top`.

## Your object

An object says with points of its own how it is held or worn. Add an empty with one of these names, with `point_` in front, such as `point_grip`. When the object is attached, its point lies exactly on the body's point, with the same up and the same forward.

<!-- table: object-points -->

| On the object | Meets on the body | For |
| --- | --- | --- |
| `grip` | `left_hand`, `right_hand` | Where a hand holds the object. Up is along the handle towards the thumb, forward is where the knuckles point |
| `second_grip` | `left_hand`, `right_hand` | Where the other hand holds a thing for two hands, such as a spade |
| `wear` | any point | What lies on the body point when the object is worn |
| `seat` | `seat` | Where the body rests on it. Up is away from the seat, forward is where the person looks |

<!-- end -->

In Blender, the Z axis of the empty is up and its -Y axis is forward.

- **Hat:** `wear` where the top of the head touches it inside. Forward is where the face looks.
- **Glasses:** `wear` in the middle, where they sit on the nose, for the point `face`.
- **Tool:** `grip` in the middle of the handle. Up is along the handle, towards the thumb. A spade also gets a `second_grip`.
- **Chair:** `seat` where the body sits. Up is away from the seat, forward is where the person looks.

Make things in their real size, in metres. They grow with the part of the body they hang on.

## Clothes that bend

A shirt cannot hang on a point, because it bends with the arms. Clothes are meshes with weights for the bones, as in [MakeABody.md](MakeABody.md). One body wears one thing at each of these places:

<!-- table: look-slots -->

| Place | For |
| --- | --- |
| `skin` | The pictures of the skin; its tint is the tone |
| `eyes` | The iris |
| `eyebrows` | Eyebrows and eyelashes |
| `hair` | Hair on the head |
| `beard` | Beard and moustache |
| `makeup` | Make-up and tattoos, painted over the skin |
| `underwear` | Closest to the skin |
| `top` | Shirts and sweaters |
| `bottom` | Pants and skirts |
| `outfit` | Dresses and suits; replaces top and bottom |
| `outerwear` | Jackets and coats, over the top |
| `socks` | Socks and tights |
| `shoes` | Shoes |
| `hat` | Hats, at head_top |
| `glasses` | Glasses, at face |
| `gloves` | Gloves |

<!-- end -->

Clothes can come in several colours. In the extras of the material, `vwColors` lists up to 8 of them, as red, green and blue between 0 and 4 in linear light. They multiply the picture, so the first one is `[1, 1, 1]`:

```json
"extras": {"vwColors": [[1, 1, 1], [0.4, 0.9, 1.6], [1.5, 0.75, 1.1]]}
```

The app picks one for each player. A simpler version that is one mesh has one material for everything. There each point says in `_PIECE`, as one unsigned byte, which piece it belongs to: 1 is the first material in the file that has `vwColors`, 2 the second, and 0 keeps its colour. One person has at most 8 such pieces.

## All points

Places and directions are those of the standard body in the rest pose, in the axes of [Skeleton.md](Skeleton.md). On your body they lie on your skin, so move the empties there.

"Server" marks the points that the server has to know, because something happens there: holding, pressing, sitting, distance. All others are only for looking at, and only the viewers' devices work them out.

<!-- table: points -->

| Point | Bone | Place (x y z) | Forward | Up | Server | For |
| --- | --- | --- | --- | --- | --- | --- |
| `head_top` | `head` | 0.0000 1.7500 0.0387 | +z | +y |  | Hats, hair, crowns |
| `forehead` | `head` | 0.0000 1.6934 0.1293 | +z | +y |  | Headbands, lamps |
| `face` | `head` | 0.0000 1.6404 0.1349 | +z | +y |  | Glasses and masks; the bridge of the nose |
| `left_ear` | `head` | 0.0729 1.6178 0.0380 | +x | +y |  | Earrings, headphones; the opening of the left ear |
| `right_ear` | `head` | -0.0729 1.6178 0.0380 | -x | +y |  | Earrings, headphones; the opening of the right ear |
| `mouth` | `head` | 0.0000 1.5665 0.1435 | +z | +y |  | Whistles, pipes, flowers; moves with the head, not with the lips |
| `neck` | `neck` | 0.0000 1.4916 0.0161 | +z | +y |  | Necklaces, scarves, collars; the middle of the neck |
| `chest` | `upperChest` | 0.0000 1.3000 0.1218 | +z | +y |  | Badges, medals, body cameras |
| `upper_back` | `upperChest` | 0.0000 1.3600 -0.0715 | -z | +y |  | Backpacks, wings, capes; forward is away from the back |
| `lower_back` | `spine` | 0.0000 1.1200 -0.0518 | -z | +y |  | Lower end of long bags and instruments; forward is away from the back |
| `waist_front` | `hips` | 0.0000 1.0200 0.1304 | +z | +y |  | Belt buckles, belt bags |
| `waist_back` | `hips` | 0.0000 1.0200 -0.0711 | -z | +y |  | Tails, tool pouches; forward is away from the back |
| `left_shoulder` | `leftShoulder` | 0.1350 1.4405 -0.0016 | +z | +y |  | Parrots, shoulder pads, bag straps; on top of the left shoulder |
| `right_shoulder` | `rightShoulder` | -0.1350 1.4405 -0.0016 | +z | +y |  | Parrots, shoulder pads, bag straps; on top of the right shoulder |
| `left_upper_arm` | `leftUpperArm` | 0.3063 1.3928 0.0064 | +z | +x |  | Armbands; the middle of the left upper arm. Up is towards the elbow |
| `right_upper_arm` | `rightUpperArm` | -0.3063 1.3928 0.0064 | +z | -x |  | Armbands; the middle of the right upper arm. Up is towards the elbow |
| `left_wrist` | `leftLowerArmTwist` | 0.6722 1.3928 0.0064 | +y | +x |  | Watches and bracelets; the middle of the left wrist. Forward is out of the back of the hand, up is towards the fingers |
| `right_wrist` | `rightLowerArmTwist` | -0.6722 1.3928 0.0064 | +y | -x |  | Watches and bracelets; the middle of the right wrist. Forward is out of the back of the hand, up is towards the fingers |
| `left_hand` | `leftHand` | 0.7622 1.3578 0.0084 | +x | +z | yes | Anything held: tools, cups, torches; inside the closed left hand. Up is out of the fist on the side of the thumb, forward is where the knuckles point |
| `right_hand` | `rightHand` | -0.7622 1.3578 0.0084 | -x | +z | yes | Anything held: tools, cups, torches; inside the closed right hand. Up is out of the fist on the side of the thumb, forward is where the knuckles point |
| `left_thumb_tip` | `leftThumbDistal` | 0.7955 1.3892 0.1038 | 0.71 0.00 0.71 | -0.71 0.00 0.71 |  | The tip of the left thumb. Forward is where it points, up is the side of the nail |
| `right_thumb_tip` | `rightThumbDistal` | -0.7955 1.3892 0.1038 | -0.71 0.00 0.71 | 0.71 0.00 0.71 |  | The tip of the right thumb. Forward is where it points, up is the side of the nail |
| `left_index_tip` | `leftIndexDistal` | 0.8728 1.3879 0.0338 | +x | +y | yes | The tip of the left index finger: pressing buttons, pointing. Forward is where it points, up is the side of the nail |
| `right_index_tip` | `rightIndexDistal` | -0.8728 1.3879 0.0338 | -x | +y | yes | The tip of the right index finger: pressing buttons, pointing. Forward is where it points, up is the side of the nail |
| `left_middle_tip` | `leftMiddleDistal` | 0.8838 1.3928 0.0064 | +x | +y |  | The tip of the left middle finger. Forward is where it points, up is the side of the nail |
| `right_middle_tip` | `rightMiddleDistal` | -0.8838 1.3928 0.0064 | -x | +y |  | The tip of the right middle finger. Forward is where it points, up is the side of the nail |
| `left_ring_tip` | `leftRingDistal` | 0.8716 1.3931 -0.0139 | +x | +y |  | The tip of the left ring finger. Forward is where it points, up is the side of the nail |
| `right_ring_tip` | `rightRingDistal` | -0.8716 1.3931 -0.0139 | -x | +y |  | The tip of the right ring finger. Forward is where it points, up is the side of the nail |
| `left_little_tip` | `leftLittleDistal` | 0.8366 1.3879 -0.0333 | +x | +y |  | The tip of the left little finger. Forward is where it points, up is the side of the nail |
| `right_little_tip` | `rightLittleDistal` | -0.8366 1.3879 -0.0333 | -x | +y |  | The tip of the right little finger. Forward is where it points, up is the side of the nail |
| `left_ring_finger` | `leftRingProximal` | 0.8035 1.3931 -0.0139 | +y | +x |  | Rings; the middle of the first part of the left ring finger. Forward is out of the back of the hand, up is towards the tip |
| `right_ring_finger` | `rightRingProximal` | -0.8035 1.3931 -0.0139 | +y | -x |  | Rings; the middle of the first part of the right ring finger. Forward is out of the back of the hand, up is towards the tip |
| `left_hip` | `hips` | 0.1652 0.9300 0.0000 | +x | +y |  | Holsters, keys, swords; on the outside of the left hip |
| `right_hip` | `hips` | -0.1652 0.9300 0.0000 | -x | +y |  | Holsters, keys, swords; on the outside of the right hip |
| `left_thigh` | `leftUpperLeg` | 0.1738 0.7200 0.0000 | +x | +y |  | Pockets, straps; on the outside of the left thigh |
| `right_thigh` | `rightUpperLeg` | -0.1738 0.7200 0.0000 | -x | +y |  | Pockets, straps; on the outside of the right thigh |
| `left_ankle` | `leftLowerLeg` | 0.1067 0.0878 -0.0019 | +z | +y |  | Anklets, spurs; the middle of the left ankle |
| `right_ankle` | `rightLowerLeg` | -0.1067 0.0878 -0.0019 | +z | +y |  | Anklets, spurs; the middle of the right ankle |
| `left_foot` | `leftFoot` | 0.1067 0.0000 0.0819 | +z | +y |  | Shoes, skates, skis; on the ground in the middle of the left sole |
| `right_foot` | `rightFoot` | -0.1067 0.0000 0.0819 | +z | +y |  | Shoes, skates, skis; on the ground in the middle of the right sole |
| `seat` | `hips` | 0.0000 0.8400 -0.0300 | +z | +y | yes | Where the body rests on a chair, horse or swing |
| `name_tag` | `head` | 0.0000 1.9500 0.0387 | +z | +y |  | The name above the head; always stays upright and turns to the viewer |
| `body_center` | `hips` | 0.0000 1.0000 0.0000 | +z | +y | yes | The middle of the body: distances, shields, safety belts |

<!-- end -->

## Versions

You cannot add points of your own. Names and their meaning never change after version 1. Later versions only add points.
