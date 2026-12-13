# Check your file

```
python3 tools/avatar/check_avatar.py my_body.glb
```

It needs only Python. It answers "fits the skeleton", or lists what is wrong and what to do about it.

- **Problem:** the file does not work as it is. The command ends with 1.
- **Advice:** the file works. Read it and decide.

Fix the first problems first. Wrong units or a body that looks backwards cause others, which go away with them. The check looks at the file and not at the beauty: look at your body in some poses as well.

## Clothes while moving

A picture at rest does not show a knee that comes through a skirt. This check moves a finished person through walking, running, jumping, sitting and raised arms, and looks from twelve sides:

```
Blender --background --python tools/avatar/check_openings.py -- my_person.glb
```

It lists skin or lower cloth that comes out where clothes cover it at rest, and triangles of cloth that are pulled to more than 2.5 times their length. Each line names the place, the pose and the side, so you can look for yourself. The simpler versions are compared with the finest one, so for the far version many lines only mean a coarser outline.

Then it looks into the edges of all clothes from 0.25, 0.6 and 1.5 m away, and counts how often it sees the back of cloth, the inside of the skin, or through the body. The inside of a skirt is counted apart, because from below one does see it. So is the inner layer of a hem right in front of its outer one.

Bent joints keep their form here as they do in the app. The steps come from the app itself. When the way people walk has changed, write them again with `vw_write_steps`; its source says how.

## All messages

The dots stand for names and numbers from your file.

<!-- table: messages -->

| Kind | Message | What to do |
| --- | --- | --- |
| Problem | ... | Export again as glTF 2.0, format 'glTF Binary (.glb)'. |
| Problem | There is no mesh named Head or Body in the file. | Name the meshes Head and Body. One of them is enough. |
| Problem | ... is not tied to the skeleton. | Give the mesh an Armature modifier with the armature VWSkeleton, and export with Skinning on. |
| Problem | The bone ... is missing. | Start from the template, or add the bone with exactly this name. |
| Problem | The bone ... hangs on ..., but belongs on .... | Change the parent of the bone in Edit Mode. |
| Problem | The bone ... is called ... here. | Rename it in Edit Mode. The weights follow the name. |
| Problem | The body is ... m tall. It was probably made in centimetres. | Scale armature and meshes by 0.01, then Object > Apply > All Transforms. |
| Problem | The body is ... m tall. It must be between ... and ... m. | Scale it. Giants are made in the world, with the size of the avatar, not in the file. |
| Problem | The lowest point is ... cm ... the ground. | Move armature and meshes so that the feet stand on 0, then apply the location. |
| Problem | The body looks backwards: its left arm is on its right side. | Turn it by 180 degrees around the vertical axis and apply the rotation. In Blender it looks along -Y. |
| Problem | ... still has a scale or a rotation that was not applied. | Select it, then Object > Apply > All Transforms. |
| Problem | The mesh ... was tied to the skeleton in another pose, at the bone .... | Pose Mode > Pose > Clear Transform > All, and export with 'Use Rest Position Armature'. |
| Problem | ...: ... of the usual length. Between ... and ... works. | Move the joints closer to those of the template. |
| Problem | The bone ... points ... degrees away from the T-pose. | Turn the limb into the pose of the template, then apply it as the rest pose. |
| Problem | ... points of ... follow no bone and will stay behind. | Weight Paint > Weights > Assign Automatic from Bones, or paint them by hand. |
| Problem | Points of ... follow more than ... bones. | Weight Paint > Weights > Limit Total, then Normalize All. |
| Problem | Head and Body do not meet at the neck: ... of ... points lie apart, up to ... mm. | Do not move the ring of points at the neck, in either mesh. |
| Problem | ...: ... of ... points at the neck are not where the standard says, up to ... mm. | A head or body alone must keep the neck ring of the template, or it fits no other. |
| Problem | ...: the neck ring follows the bones differently, at ... points. It opens when the head turns. | Copy the weights of the neck ring from the template. |
| Problem | The face shape ... is called ... here. | Rename the shape key. |
| Problem | The face shape ... moves the neck ring by ... mm. | Reset the neck ring in this shape: Vertex > Blend from Shape > Basis. |
| Problem | There is no attachment point .... | Use a name from the list. You cannot add new ones. |
| Problem | The attachment point ... hangs on ..., but belongs on .... | Parent the empty to that bone, with 'Keep Transform'. |
| Problem | The attachment point ... lies ... cm from where it belongs. | Move the empty back to its place on the body. |
| Problem | ...: ... triangles. At most .... | Delete skin under the clothes, or add a Decimate modifier and apply it before the export. |
| Problem | The picture ... has ... x ... pixels. At most ... x .... | Make the picture smaller. |
| Problem | The file has ... MB. At most ... MB. | Make pictures smaller, and save them as JPEG where nothing is see-through. |
| Advice | ... bones that may be left out are missing: .... | Fine if you meant it. Those parts of the body will not move. |
| Advice | ... bones are not part of the skeleton and never move by themselves: .... | Delete them, or leave them out of the weights. |
| Advice | ...: the shading changes at the neck, up to ... degrees. A line may show. | Copy the normals of the neck ring with a Data Transfer modifier. |
| Advice | The neck differs from the standard, so this head and this body fit only each other. | Fine for a finished person. |
| Advice | ... face shapes are missing: .... | The face moves without them, with less expression. |
| Advice | ... face shapes are not part of the standard and are never used: .... | Delete them to save space. |
| Advice | ... face shapes move nothing: .... | Sculpt them, or delete the shape keys. |
| Advice | ... attachment points are missing: .... | Things are then worn where the standard body has them. Copy the empties of the template. |
| Advice | The attachment point ... is turned by ... degrees. | In Blender, its Z axis is up and its -Y axis is forward. |
| Advice | There is no simpler version for ... (...). | Without it, the body costs more from far away, and may be left out of a crowd. |

<!-- end -->
