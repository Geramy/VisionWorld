"""Everything the check can say. docs/avatar/Checking.md shows this table."""
from dataclasses import dataclass

PROBLEM, ADVICE = "Problem", "Advice"

# name: (how bad, what it says, what to do)
MESSAGES = {
    "unreadable": (PROBLEM, "{why}", "Export again as glTF 2.0, format 'glTF Binary (.glb)'."),
    "nothing": (PROBLEM, "There is no mesh named Head or Body in the file.",
                "Name the meshes Head and Body. One of them is enough."),
    "no_skin": (PROBLEM, "{mesh} is not tied to the skeleton.",
                "Give the mesh an Armature modifier with the armature VWSkeleton, and export with Skinning on."),
    "bone_missing": (PROBLEM, "The bone {bone} is missing.",
                     "Start from the template, or add the bone with exactly this name."),
    "bone_optional": (ADVICE, "{count} bones that may be left out are missing: {bones}.",
                      "Fine if you meant it. Those parts of the body will not move."),
    "bone_parent": (PROBLEM, "The bone {bone} hangs on {found}, but belongs on {wanted}.",
                    "Change the parent of the bone in Edit Mode."),
    "bone_renamed": (PROBLEM, "The bone {found} is called {wanted} here.",
                     "Rename it in Edit Mode. The weights follow the name."),
    "bone_unknown": (ADVICE, "{count} bones are not part of the skeleton and never move by themselves: {bones}.",
                     "Delete them, or leave them out of the weights."),
    "centimetres": (PROBLEM, "The body is {height:.0f} m tall. It was probably made in centimetres.",
                    "Scale armature and meshes by 0.01, then Object > Apply > All Transforms."),
    "height": (PROBLEM, "The body is {height:.2f} m tall. It must be between {low} and {high} m.",
               "Scale it. Giants are made in the world, with the size of the avatar, not in the file."),
    "floor": (PROBLEM, "The lowest point is {away:.0f} cm {side} the ground.",
              "Move armature and meshes so that the feet stand on 0, then apply the location."),
    "facing": (PROBLEM, "The body looks backwards: its left arm is on its right side.",
               "Turn it by 180 degrees around the vertical axis and apply the rotation. In Blender it looks along -Y."),
    "scaled": (PROBLEM, "{thing} still has a scale or a rotation that was not applied.",
               "Select it, then Object > Apply > All Transforms."),
    "not_rest": (PROBLEM, "The mesh {mesh} was tied to the skeleton in another pose, at the bone {bone}.",
                 "Pose Mode > Pose > Clear Transform > All, and export with 'Use Rest Position Armature'."),
    "length": (PROBLEM, "{part}: {ratio:.0%} of the usual length. Between {low:.0%} and {high:.0%} works.",
               "Move the joints closer to those of the template."),
    "direction": (PROBLEM, "The bone {bone} points {degrees:.0f} degrees away from the T-pose.",
                  "Turn the limb into the pose of the template, then apply it as the rest pose."),
    "unweighted": (PROBLEM, "{count} points of {mesh} follow no bone and will stay behind.",
                   "Weight Paint > Weights > Assign Automatic from Bones, or paint them by hand."),
    "too_many_weights": (PROBLEM, "Points of {mesh} follow more than {most} bones.",
                         "Weight Paint > Weights > Limit Total, then Normalize All."),
    "seam_open": (PROBLEM, "Head and Body do not meet at the neck: {count} of {total} points lie apart, up to {away:.1f} mm.",
                  "Do not move the ring of points at the neck, in either mesh."),
    "seam_moved": (PROBLEM, "{mesh}: {count} of {total} points at the neck are not where the standard says, up to {away:.1f} mm.",
                   "A head or body alone must keep the neck ring of the template, or it fits no other."),
    "seam_weights": (PROBLEM, "{mesh}: the neck ring follows the bones differently, at {count} points. It opens when the head turns.",
                     "Copy the weights of the neck ring from the template."),
    "seam_normals": (ADVICE, "{mesh}: the shading changes at the neck, up to {degrees:.0f} degrees. A line may show.",
                     "Copy the normals of the neck ring with a Data Transfer modifier."),
    "seam_own": (ADVICE, "The neck differs from the standard, so this head and this body fit only each other.",
                 "Fine for a finished person."),
    "shape_missing": (ADVICE, "{count} face shapes are missing: {shapes}.",
                      "The face moves without them, with less expression."),
    "shape_renamed": (PROBLEM, "The face shape {found} is called {wanted} here.", "Rename the shape key."),
    "shape_unknown": (ADVICE, "{count} face shapes are not part of the standard and are never used: {shapes}.",
                      "Delete them to save space."),
    "shape_empty": (ADVICE, "{count} face shapes move nothing: {shapes}.", "Sculpt them, or delete the shape keys."),
    "shape_seam": (PROBLEM, "The face shape {shape} moves the neck ring by {away:.1f} mm.",
                   "Reset the neck ring in this shape: Vertex > Blend from Shape > Basis."),
    "point_missing": (ADVICE, "{count} attachment points are missing: {points}.",
                      "Things are then worn where the standard body has them. Copy the empties of the template."),
    "point_unknown": (PROBLEM, "There is no attachment point {found}.{hint}",
                      "Use a name from the list. You cannot add new ones."),
    "point_parent": (PROBLEM, "The attachment point {point} hangs on {found}, but belongs on {wanted}.",
                     "Parent the empty to that bone, with 'Keep Transform'."),
    "point_far": (PROBLEM, "The attachment point {point} lies {away:.0f} cm from where it belongs.",
                  "Move the empty back to its place on the body."),
    "point_turned": (ADVICE, "The attachment point {point} is turned by {degrees:.0f} degrees.",
                     "In Blender, its Z axis is up and its -Y axis is forward."),
    "triangles": (PROBLEM, "{level}: {count} triangles. At most {most}.",
                  "Delete skin under the clothes, or add a Decimate modifier and apply it before the export."),
    "level_missing": (ADVICE, "There is no simpler version for {level} ({suffix}).",
                      "Without it, the body costs more from far away, and may be left out of a crowd."),
    "texture": (PROBLEM, "The picture {picture} has {wide} x {high} pixels. At most {most} x {most}.",
                "Make the picture smaller."),
    "file_size": (PROBLEM, "The file has {megabytes:.0f} MB. At most {most} MB.",
                  "Make pictures smaller, and save them as JPEG where nothing is see-through."),
}


@dataclass(frozen=True)
class Finding:
    name: str
    text: str

    @property
    def problem(self):
        return MESSAGES[self.name][0] == PROBLEM

    def __str__(self):
        kind, _, remedy = MESSAGES[self.name]
        return f"{kind}: {self.text}\n  {remedy}"


def finding(name, **values):
    return Finding(name, MESSAGES[name][1].format(**values))


def some(names, most=6):
    """A list that stays readable."""
    names = list(names)
    return ", ".join(names[:most]) + (f" and {len(names) - most} more" if len(names) > most else "")
