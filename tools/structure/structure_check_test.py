#!/usr/bin/env python3
import tempfile
import unittest
from pathlib import Path

from structure_check import MAX_LINES, StructureCheck


class StructureCheckTest(unittest.TestCase):
    def check(self, path, text, project="Demo"):
        with tempfile.TemporaryDirectory() as root:
            file = Path(root) / "projects" / project / path
            file.parent.mkdir(parents=True)
            file.write_text(text, encoding="utf-8")
            return StructureCheck(root).run()

    def test_accepts_one_class_in_its_own_header(self):
        self.assertEqual(self.check("include/Demo/Land/Parcel.hpp", "class Other;\nclass Parcel {\n};\n"), [])

    def test_rejects_a_giant_file(self):
        self.assertIn("limit", self.check("src/Land/Parcel.cpp", "//\n" * (MAX_LINES + 1))[0])

    def test_rejects_two_classes_in_one_header(self):
        self.assertIn("several", self.check("include/Demo/Land/A.hpp", "class A {\n};\nclass B\n{\n};\n")[0])

    def test_rejects_a_header_named_differently(self):
        self.assertIn("named after", self.check("include/Demo/Land/Misc.hpp", "class Parcel {\n};\n")[0])

    def test_rejects_files_without_a_subject_folder(self):
        self.assertIn("<Subject>", self.check("include/Demo/Parcel.hpp", "")[0])
        self.assertIn("<Subject>", self.check("src/Parcel.cpp", "")[0])

    def test_rejects_a_number_of_the_database_that_is_used_twice_or_left_out(self):
        self.assertEqual(self.check("migrations/0001_land.sql", ""), [])
        self.assertIn("0001", self.check("migrations/0002_land.sql", "")[0])
        with tempfile.TemporaryDirectory() as root:
            folder = Path(root) / "projects/Demo/migrations"
            folder.mkdir(parents=True)
            for name in ("0001_a.sql", "0001_b.sql"):
                (folder / name).touch()
            self.assertEqual(len(StructureCheck(root).run()), 1)

    def test_requires_a_category_folder_for_packets(self):
        header = "class VWSayPacket {\n};\n"
        self.assertEqual(self.check("include/Demo/Packets/Chat/VWSayPacket.hpp", header), [])
        self.assertIn("Category", self.check("include/Demo/Packets/VWSayPacket.hpp", header)[0])
        self.assertIn("Category", self.check("include/Demo/Packets/Core/VWSayPacket.hpp", header)[0])

    def test_rejects_names_with_spaces(self):
        self.assertIn("plain", self.check("include/Demo/Land/Par cel.hpp", "")[0])

    def test_rejects_files_outside_the_layout(self):
        self.assertIn("belongs", self.check("stuff/Parcel.cpp", "")[0])

    def test_keeps_the_world_out_of_the_view(self):
        moves = "auto place = simd_mul(world_from_head, spot);\n"
        self.assertIn("follow the head", self.check("src/Hud/Clock.mm", moves)[0])
        self.assertEqual(self.check("src/Land/Clock.mm", moves), [])
        scene = "constant VWSceneUniforms& scene\n"
        flat = "#include <Demo/Hud/FlatSpace.h>\n"
        self.assertIn("line 2", self.check("src/Map/Map.metal", flat + scene)[0])
        self.assertEqual(self.check("src/Map/MapLand.metal", scene), [])

    def test_keeps_the_game_out_of_the_physics(self):
        server = "#include <VWServer/World/WorldRules.hpp>\n"
        shared = "#include <VWShared/Globe/Place.hpp>\n#include <vector>\n"
        self.assertIn("must not know", self.check("src/World/Step.cpp", server, "VWPhysics")[0])
        self.assertEqual(self.check("src/World/Step.cpp", shared, "VWPhysics"), [])
        self.assertEqual(self.check("src/World/Step.cpp", server), [])


if __name__ == "__main__":
    unittest.main()
