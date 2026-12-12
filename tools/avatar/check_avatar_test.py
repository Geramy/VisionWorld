#!/usr/bin/env python3
"""Breaks copies of the template in the ways artists do, and reads what the check says."""
import struct
import sys
import unittest
from array import array
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))

from check_avatar import check  # noqa: E402
from checking.messages import MESSAGES, finding  # noqa: E402
from checking.extras import picture_size  # noqa: E402
from definition import Definition  # noqa: E402
from glb import Glb, pack  # noqa: E402

TEMPLATE = (Path(__file__).parent / "template/template.glb").read_bytes()
DEFINITION = Definition()


class Copy:
    """A copy of the template that can be changed."""

    def __init__(self):
        self.glb = Glb(TEMPLATE)
        self.json, self.binary = self.glb.json, bytearray(self.glb.binary)

    def node(self, name):
        return next(node for node in self.json["nodes"] if node.get("name") == name)

    def number(self, name):
        return self.json["nodes"].index(self.node(name))

    def mesh(self, name):
        return self.json["meshes"][self.node(name)["mesh"]]

    def change(self, name, attribute, change):
        """Replaces every row of numbers by what `change` makes of it."""
        accessor = self.json["accessors"][self.mesh(name)["primitives"][0]["attributes"][attribute]]
        rows = self.glb.rows(self.mesh(name)["primitives"][0]["attributes"][attribute])
        view = self.json["bufferViews"][accessor["bufferView"]]
        data = array("f", [value for row in rows for value in change(row)]).tobytes()
        start = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
        self.binary[start:start + len(data)] = data

    def change_all(self, change):
        for name in [node["name"] for node in self.json["nodes"] if "mesh" in node]:
            for part in self.mesh(name)["primitives"][:1]:
                self.change(name, "POSITION", change)

    def leave_out(self, *names):
        for name in names:
            node = self.node(name)
            del node["mesh"], node["skin"]

    def findings(self):
        self.json["buffers"][0]["byteLength"] = len(self.binary)
        return check(pack(self.json, self.binary), DEFINITION)

    def problems(self):
        return {found.name for found in self.findings() if found.problem}

    def advice(self):
        return {found.name for found in self.findings() if not found.problem}


class GoodFiles(unittest.TestCase):
    def test_the_template_fits(self):
        self.assertEqual(Copy().problems(), set())
        self.assertEqual(Copy().advice(), {"level_missing"})

    def test_a_head_alone_fits(self):
        copy = Copy()
        copy.leave_out("Body")
        self.assertEqual([str(found) for found in copy.findings()], [])

    def test_a_body_alone_fits(self):
        copy = Copy()
        copy.leave_out("Head", "Eyes", "Teeth", "Tongue", "Brows", "Lashes")
        self.assertEqual([str(found) for found in copy.findings()], [])

    def test_everybody_may_have_another_form_below_the_neck(self):
        copy = Copy()
        copy.change("Body", "POSITION", lambda p: (p[0], p[1], p[2] * 1.2 if p[1] < 1.3 else p[2]))
        self.assertEqual(copy.problems(), set())


class BrokenFiles(unittest.TestCase):
    def assert_problem(self, copy, name):
        self.assertIn(name, copy.problems())

    def test_files_that_cannot_be_read(self):
        for data in (b"", b"a picture", TEMPLATE[:5000], TEMPLATE[:12] + b"\0" * 400):
            self.assertEqual([found.name for found in check(data)], ["unreadable"])

    def test_damaged_files_never_crash(self):
        for at in range(0, 40000, 997):
            data = bytearray(TEMPLATE)
            data[20 + at] ^= 0x15
            check(bytes(data), DEFINITION)

    def test_no_body_and_no_head(self):
        copy = Copy()
        copy.node("Body")["name"], copy.node("Head")["name"] = "Cube", "Sphere"
        self.assertEqual(copy.problems(), {"nothing"})

    def test_centimetres(self):
        copy = Copy()
        copy.change_all(lambda p: [value * 100 for value in p])
        self.assert_problem(copy, "centimetres")

    def test_too_small_and_floating(self):
        copy = Copy()
        copy.change_all(lambda p: (p[0], p[1] * 0.5 + 0.3, p[2]))
        self.assertLessEqual({"height", "floor"}, copy.problems())

    def test_looking_backwards(self):
        copy = Copy()
        copy.node("VWSkeleton")["rotation"] = [0, 1, 0, 0]
        self.assert_problem(copy, "facing")

    def test_scale_that_was_not_applied(self):
        copy = Copy()
        copy.node("VWSkeleton")["scale"] = [1.1, 1.1, 1.1]
        self.assert_problem(copy, "scaled")

    def test_names_of_mixamo(self):
        copy = Copy()
        copy.node("leftUpperArm")["name"] = "mixamorig:LeftArm"
        texts = [found.text for found in copy.findings()]
        self.assertIn("The bone mixamorig:LeftArm is called leftUpperArm here.", texts)

    def test_a_bone_that_must_be_there(self):
        copy = Copy()
        copy.node("leftLowerLeg")["name"] = "something"
        self.assert_problem(copy, "bone_missing")
        self.assertIn("bone_unknown", copy.advice())

    def test_a_bone_on_the_wrong_parent(self):
        copy = Copy()
        hand = copy.number("leftHand")
        copy.node("leftLowerArm")["children"].remove(hand)
        copy.node("leftUpperArm")["children"].append(hand)
        self.assert_problem(copy, "bone_parent")

    def test_a_mesh_tied_in_another_pose(self):
        copy = Copy()
        copy.node("leftUpperArm")["rotation"] = [0, 0, 0, 1]
        self.assert_problem(copy, "not_rest")

    def test_arms_that_hang_down(self):
        copy = Copy()
        copy.node("leftUpperArm")["rotation"] = [1, 0, 0, 0]
        self.assert_problem(copy, "direction")

    def test_very_long_legs(self):
        copy = Copy()
        for name in ("leftLowerLeg", "rightLowerLeg"):
            node = copy.node(name)
            node["translation"] = [value * 2.5 for value in node["translation"]]
        self.assert_problem(copy, "length")

    def test_points_without_bones(self):
        copy = Copy()
        count = iter(range(10 ** 6))
        copy.change("Body", "WEIGHTS_0", lambda row: (0, 0, 0, 0) if next(count) < 7 else row)
        self.assertIn("7 points of Body follow no bone and will stay behind.",
                      [found.text for found in copy.findings()])

    def test_a_mesh_without_armature(self):
        copy = Copy()
        del copy.node("Teeth")["skin"]
        self.assert_problem(copy, "no_skin")

    def test_a_gap_at_the_neck(self):
        copy = Copy()
        copy.change("Head", "POSITION", lambda p: (p[0], p[1] + 0.004, p[2]))
        self.assert_problem(copy, "seam_open")

    def test_a_head_alone_with_another_neck(self):
        copy = Copy()
        copy.leave_out("Body")
        copy.change("Head", "POSITION", lambda p: (p[0] * 1.1, p[1], p[2]))
        self.assert_problem(copy, "seam_moved")

    def test_a_neck_that_follows_other_bones(self):
        copy = Copy()
        copy.change("Head", "WEIGHTS_0", lambda row: (1, 0, 0, 0))
        self.assert_problem(copy, "seam_weights")


class ShapesPointsAndCosts(unittest.TestCase):
    def test_other_spellings_of_face_shapes(self):
        copy = Copy()
        names = copy.mesh("Head")["extras"]["targetNames"]
        names[names.index("eyeBlinkLeft")] = "eyeBlink_L"
        names[names.index("jawOpen")] = "wide open"
        texts = [found.text for found in copy.findings()]
        self.assertIn("The face shape eyeBlink_L is called eyeBlinkLeft here.", texts)
        self.assertIn("shape_unknown", copy.advice())

    def test_a_face_shape_that_moves_the_neck(self):
        copy = Copy()
        mesh = copy.mesh("Head")
        # A shape may be any offsets: here, the normals of the head.
        number = mesh["extras"]["targetNames"].index("jawOpen")
        mesh["primitives"][0]["targets"][number]["POSITION"] = mesh["primitives"][0]["attributes"]["NORMAL"]
        self.assertIn("shape_seam", copy.problems())

    def test_a_point_with_a_wrong_name(self):
        copy = Copy()
        copy.node("point_head_top")["name"] = "point_headtop"
        texts = [found.text for found in copy.findings()]
        self.assertIn("There is no attachment point point_headtop. Did you mean point_head_top?", texts)
        self.assertIn("point_missing", copy.advice())

    def test_a_point_in_the_wrong_place(self):
        copy = Copy()
        copy.node("point_left_hand")["translation"] = [0, 0.6, 0]
        self.assertIn("point_far", copy.problems())

    def test_a_point_on_the_wrong_bone(self):
        copy = Copy()
        point = copy.number("point_left_hand")
        for node in copy.json["nodes"]:
            if point in node.get("children", []):
                node["children"].remove(point)
        copy.node("rightHand").setdefault("children", []).append(point)
        self.assertIn("point_parent", copy.problems())

    def test_too_many_triangles_at_a_distance(self):
        copy = Copy()
        copy.node("Body")["name"] = "Body_LOD2"
        self.assertIn("triangles", copy.problems())

    def test_sizes_of_pictures(self):
        png = b"\x89PNG\r\n\x1a\n" + struct.pack(">I4sII", 13, b"IHDR", 4096, 2048)
        jpeg = b"\xff\xd8\xff\xe0" + struct.pack(">H", 4) + b"ab\xff\xc0" + struct.pack(">HBHH", 17, 8, 300, 400) + b"abc"
        self.assertEqual([picture_size(png), picture_size(jpeg), picture_size(b"GIF89a")],
                         [(4096, 2048), (400, 300), (0, 0)])

    def test_every_message_can_be_written(self):
        values = dict.fromkeys("why mesh bone count bones found wanted side thing part points hint point level "
                               "suffix picture shape shapes total".split(), "x")
        numbers = dict.fromkeys("height low high away ratio degrees most wide megabytes".split(), 1.0)
        for name, (_, _, remedy) in MESSAGES.items():
            self.assertTrue(finding(name, **values, **numbers).text)
            self.assertTrue(remedy.endswith("."))


if __name__ == "__main__":
    unittest.main()
