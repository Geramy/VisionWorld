"""Writes a .vwform file beside a .vwperson: what the sliders do to this person, and which
part of a look each surface belongs to. VWClientCore/Body/FormFile.hpp reads it and has the
same records; change both together, and VERSION with them."""
import struct

import numpy as np

MARK, VERSION = b"VWFORMED", 1
MOVE = np.dtype([("step", "<u2"), ("offset", "<i2", 3)])
LOOSE_BONES = 3  # Both eyes and the jaw.
NO_SLOT = 0xFFFFFFFF
SMALLEST_MOVE = 0.0002
FARTHEST = 0.00002  # Metres between a point here and the same one in the .glb.


def fingerprint(data):
    """FNV-1a over words of four bytes. It tells whether both files belong together."""
    value = 0xCBF29CE484222325
    for word in np.frombuffer(data, "<u4").tolist():
        value = ((value ^ word) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return value


class Form:
    """`path` is the .slides.npz that make_people.py puts beside a .glb."""

    def __init__(self, path, definition):
        self.rows = np.load(path)
        self.sliders = [slider["name"] for slider in definition["sliders"]]
        self.slots = [slot["name"] for slot in definition["lookSlots"]]
        self.colors = np.zeros((len(self.slots), 3))
        for number, name in enumerate(self.slots):
            if f"colors/{name}" in self.rows:
                self.colors[number] = self.rows[f"colors/{name}"]

    def _meshes(self, level):
        names = [key.removesuffix("/points") for key in self.rows.files if key.endswith("/points")]
        return [name for name in names if ("_LOD" in name) == (level > 0) and (not level or name.endswith(str(level)))]

    def _found(self, mesh, level):
        """The mesh and the number of each point in this file, by its place."""
        names = self._meshes(level)
        every = np.vstack([self.rows[f"{name}/points"] for name in names])
        owner = np.concatenate([np.full(len(self.rows[f"{name}/points"]), i) for i, name in enumerate(names)])
        number = np.concatenate([np.arange(len(self.rows[f"{name}/points"])) for name in names])
        exact = {tuple(place): index for index, place in enumerate((every + 0.0).astype("f4").tolist())}
        at = np.array([exact.get(tuple(place), -1) for place in (mesh.points + 0.0).astype("f4").tolist()])
        for missing in np.nonzero(at < 0)[0]:
            apart = np.linalg.norm(every - mesh.points[missing], axis=1)
            at[missing] = apart.argmin()
            if apart.min() > FARTHEST:
                raise ValueError("The sliders were made for another .glb")
        return names, owner[at], number[at]

    def slots_at(self, mesh, level):
        """The slot of each point, or -1."""
        names, owner, number = self._found(mesh, level)
        parts, slots = list(self.rows["parts"]), list(self.rows["slots"])
        found = np.full(len(mesh.points), -1)
        for index, name in enumerate(names):
            mine = owner == index
            if f"{name}/pieces" in self.rows:
                of_part = np.array([self._slot(slot) for slot in slots])
                found[mine] = of_part[self.rows[f"{name}/pieces"][number[mine]].astype(int) - 1]
            else:
                found[mine] = self._slot(slots[parts.index(name)])
        return found

    def _slot(self, name):
        return self.slots.index(name) if name else -1

    def slides(self, meshes):
        """(slider, is high, offsets of all points, places of the loose bones) for each end."""
        found = [self._found(mesh, level) for level, mesh in enumerate(meshes)]
        for slider, name in enumerate(self.sliders):
            for is_high, sign in ((0, "-"), (1, "+")):
                if f"bones/{name}{sign}" not in self.rows:
                    continue
                offsets = [np.zeros((len(mesh.points), 3)) for mesh in meshes]
                for (names, owner, number), target in zip(found, offsets):
                    for index, part in enumerate(names):
                        key = f"{part}/{name}{sign}"
                        if key in self.rows:
                            target[owner == index] = self.rows[key][number[owner == index]]
                yield slider, is_high, np.vstack(offsets), self.rows[f"bones/{name}{sign}"]


def split_surfaces(form, meshes, materials):
    """One surface never covers two slots. Returns all surfaces and the slot of each."""
    every, keys = [], {}
    for level, mesh in enumerate(meshes):
        slots = form.slots_at(mesh, level)
        now = np.zeros(len(mesh.points), int)
        for old, slot in sorted(set(zip(mesh.materials.tolist(), slots.tolist()))):
            if (old, slot) not in keys:
                keys[old, slot] = len(every)
                every.append((materials[old], slot))
            now[(mesh.materials == old) & (slots == slot)] = keys[old, slot]
        mesh.materials = now
    return [material for material, _ in every], [slot for _, slot in every]


def steps(points):
    """Numbers of points as steps from the one before, of which none may be too long."""
    found = np.diff(points, prepend=0)
    if len(found) and found.max() > 0xFFFF:
        raise ValueError("Two points that a slider moves are too far apart in the file")
    return found


def form_bytes(form, meshes, slots, points):
    """`points` are those of the .vwperson, as bytes."""
    records, moves = [], []
    slides = [(slider, is_high, offsets, bones) for slider, is_high, offsets, bones in form.slides(meshes)]
    move_size = max(np.abs(offsets).max() for *_, offsets, _ in slides)
    for slider, is_high, offsets, bones in slides:
        moved = np.nonzero(np.abs(offsets).max(axis=1) > SMALLEST_MOVE)[0]
        rows = np.zeros(len(moved), MOVE)
        rows["step"] = steps(moved)
        rows["offset"] = np.rint(offsets[moved] / move_size * 32767)
        records.append(struct.pack(f"<4I{3 * LOOSE_BONES}f", slider, is_high, sum(map(len, moves)), len(rows),
                                   *bones.ravel()))
        moves.append(rows)
    head = MARK + struct.pack("<IQ4If", VERSION, fingerprint(points), len(form.slots), len(slots), len(records),
                              sum(map(len, moves)), move_size)
    head += form.colors.astype("<f4").tobytes()
    head += np.array([NO_SLOT if slot < 0 else slot for slot in slots], "<u4").tobytes()
    return head + b"".join(records) + b"".join(rows.tobytes() for rows in moves)
