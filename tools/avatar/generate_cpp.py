#!/usr/bin/env python3
"""Writes the C++ names and tables of the skeleton. The build runs it:
  generate_cpp.py <folder>
"""
import sys
from pathlib import Path

from definition import Definition
from skin_template import patches

HEADER = "// Made from tools/avatar/skeleton.json by generate_cpp.py.\n#pragma once\n\n"
FOR_EVER = 1e9  # Metres.


def camel(name):
    """head_top and leftEye become HeadTop and LeftEye."""
    return "".join(word[0].upper() + word[1:] for word in name.split("_"))


def text(value):
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'


def number(value):
    return f"{float(value)!r}F"


def vector(values):
    return "{" + ", ".join(map(number, values)) + "}"


def optional(kind, name):
    return "std::nullopt" if name is None else f"{kind}::{camel(name)}"


def enumeration(kind, names):
    lines = "".join(f"    {camel(name)},\n" for name in names)
    return f"enum class {kind} : std::uint8_t {{\n{lines}}};\n\n"


def table(record, name, rows):
    lines = "".join("    {" + ", ".join(row) + "},\n" for row in rows)
    return f"inline constexpr {record} {name}[] = {{\n{lines}}};\n\n"


def ids(definition):
    kinds = (("Bone", "bones"), ("BodyPart", "parts"), ("FaceShape", "faceShapes"),
             ("BodyPoint", "points"), ("LookSlider", "sliders"), ("LookSlot", "lookSlots"),
             ("Landmark", "landmarks"), ("HelperBone", "helpers"),
             ("JointShape", "jointShapes"))
    yield HEADER + "#include <cstdint>\n\nnamespace vw::avatar {\n\n"
    for kind, key in kinds:
        yield enumeration(kind, [entry["name"] for entry in definition[key]])
    yield enumeration("BoneLength", definition["lengths"])
    yield enumeration("SkeletonSource", ["estimated", "head", "hand"])
    yield "}  // namespace vw::avatar\n"


def tables(definition):
    yield HEADER + "#include <VWShared/Avatar/SkeletonRecords.hpp>\n\n#include <cstddef>\n\nnamespace vw::avatar::tables {\n\n"
    yield f"inline constexpr int kVersion = {definition['version']};\n"
    yield f"inline constexpr std::size_t kLengthCount = {len(definition['lengths'])};\n"
    yield f"inline constexpr float kHeightMetres = {number(definition['height'])};\n"
    yield f"inline constexpr float kEyeHeightMetres = {number(definition['eyeHeight'])};\n\n"
    yield table("BoneRecord", "kBones", (
        (text(bone["name"]), optional("Bone", bone["parent"]), vector(bone["position"]),
         f"BodyPart::{camel(bone['part'])}", f"SkeletonSource::{camel(bone['source'])}",
         optional("BoneLength", bone["length"]), str(bone["required"]).lower())
        for bone in definition["bones"]))
    yield table("HelperRecord", "kHelpers", (
        (text(helper["name"]), f"Bone::{camel(helper['parent'])}") for helper in definition["helpers"]))
    for name, value in definition["skirt"].items():
        yield f"inline constexpr float kSkirt{camel(name)} = {number(value)};\n"
    yield "\n"
    yield table("PartRecord", "kParts", (
        (text(part["name"]), f"SkeletonSource::{camel(part['source'])}") for part in definition["parts"]))
    yield table("NameRecord", "kFaceShapes", ((text(shape["name"]),) for shape in definition["faceShapes"]))
    yield table("NameRecord", "kJointShapes", ((text(shape["name"]),) for shape in definition["jointShapes"]))
    yield table("PointRecord", "kPoints", (
        (text(point["name"]), f"Bone::{camel(point['parent'])}", vector(point["position"]),
         vector(point["forward"]), vector(point["up"]), f"BoneLength::{camel(point['scalesWith'])}", str(point["follows"] == "skin").lower(),
         str(point["server"]).lower()) for point in definition["points"]))
    yield table("SliderRecord", "kSliders", (
        (text(slider["name"]), text(slider["low"]), text(slider["high"]), number(slider["range"][0]),
         str(slider["shape"]).lower())
        for slider in definition["sliders"]))
    yield table("SliderLengthRecord", "kSliderLengths", (
        (f"LookSlider::{camel(slider['name'])}", f"BoneLength::{camel(length)}", number(low), number(high))
        for slider in definition["sliders"] for length, (low, high) in slider["lengths"].items()))
    yield table("NameRecord", "kSlots", ((text(slot["name"]),) for slot in definition["lookSlots"]))
    yield table("DriveRecord", "kDrives", (
        (f"FaceShape::{camel(drive['shape'])}", f"Bone::{camel(drive['bone'])}", vector(drive["turn"]),
         number(drive["degrees"]), vector(drive["move"])) for drive in definition["drives"]))
    yield table("LevelRecord", "kLevels", (
        (text(level["name"]), number(level["up_to_metres"] or FOR_EVER)) for level in definition.levels()))
    yield "}  // namespace vw::avatar::tables\n"


def skin_template():
    yield HEADER.replace("skeleton.json", "skin_template.json")
    yield "#include <VWClientCore/Look/SkinTemplate.hpp>\n\nnamespace vw::client::tables {\n\n"
    yield table("SkinTemplate::Patch", "kSkinPatches", (
        (vector(patch.cut), vector((*patch.start, *patch.end)), str(patch.turned).lower()) for patch in patches()))
    yield "}  // namespace vw::client::tables\n"


def main():
    folder = Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    definition = Definition()
    (folder / "SkeletonIds_generated.hpp").write_text("".join(ids(definition)), encoding="utf-8")
    (folder / "SkeletonTables_generated.hpp").write_text("".join(tables(definition)), encoding="utf-8")
    (folder / "SkinTemplate_generated.hpp").write_text("".join(skin_template()), encoding="utf-8")


if __name__ == "__main__":
    main()
