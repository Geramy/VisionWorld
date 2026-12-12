"""Writes a .vwperson file. VWClientCore/Body/PersonFile.hpp reads it and has the same
records; change both together, and VERSION with them."""
import struct

import numpy as np

MARK, VERSION = b"VWPERSON", 2
POINT = np.dtype([("place", "<u2", 3), ("material", "<u2"), ("normal", "<i2", 2), ("uv", "<u2", 2),
                  ("bones", "u1", 4), ("weights", "u1", 4), ("tint", "u1", 3), ("shade", "u1")])
MOVE = np.dtype([("offset", "<i2", 3), ("shape", "<u2")])
SMALLEST_MOVE = 0.0001
MOST_PIECES = MOST_DYES = 8
# So many places for pictures the app has for one person.
MOST_PICTURES = 19


def whole_weights(weights):
    """Shares as bytes that add up to exactly 255."""
    whole = np.rint(weights * 255).astype(int)
    whole[np.arange(len(whole)), whole.argmax(axis=1)] += 255 - whole.sum(axis=1)
    return whole


def folded(normals):
    """A direction as two numbers: the point where it meets an octahedron, laid flat."""
    flat = normals / np.abs(normals).sum(axis=1, keepdims=True).clip(1e-9)
    x, y = flat[:, 0], flat[:, 1]
    below = flat[:, 2] < 0
    signs = np.where(flat[:, :2] >= 0, 1.0, -1.0)
    return np.where(below[:, None], (1 - np.abs(np.stack([y, x], axis=1))) * signs, np.stack([x, y], axis=1))


class PersonFile:
    def __init__(self, places, materials, pieces, meshes):
        if len(pieces) > MOST_PIECES or any(len(dyes) > MOST_DYES for dyes in pieces):
            raise ValueError("Too many pieces of clothing with colors, or too many colors")
        pictures = {name for material in materials for name in (material.color, material.slope) if name}
        if len(pictures) > MOST_PICTURES:
            raise ValueError(f"{len(pictures)} pictures, but at most {MOST_PICTURES} fit")
        self.places, self.materials, self.pieces = places, materials, pieces
        every = np.vstack([mesh.points for mesh in meshes])
        self.low, self.size = every.min(axis=0), np.ptp(every, axis=0)
        largest = [np.abs(offsets).max() for mesh in meshes for offsets in mesh.moves.values()]
        self.move_size = max(largest, default=1.0)
        self.points, self.indices, self.starts, self.moves, self.levels = [], [], [], [], []
        for mesh in meshes:
            self._add(mesh)

    def _add(self, mesh):
        if len(mesh.points) > 0x10000:
            raise ValueError("A level has too many points")
        rows = np.zeros(len(mesh.points), POINT)
        rows["place"] = np.rint((mesh.points - self.low) / self.size * 65535)
        rows["material"] = mesh.materials
        rows["normal"] = np.rint(folded(mesh.normals) * 32767)
        rows["uv"] = np.rint(mesh.uvs * 65535)
        rows["bones"] = np.where(mesh.weights > 0, mesh.bones, mesh.bones[:, :1])
        rows["weights"] = whole_weights(mesh.weights)
        rows["tint"] = np.rint(np.sqrt(mesh.tints) * 255)
        rows["shade"] = np.rint(mesh.shade * 255)
        starts, moves = self._moves(mesh)
        level = [sum(map(len, self.points)), len(rows), sum(map(len, self.starts)), len(starts) - 1]
        for triangles in mesh.triangles:
            level += [sum(map(len, self.indices)), triangles.size]
            self.indices.append(triangles.ravel().astype("<u2"))
        self.levels.append(level)
        self.points.append(rows)
        self.starts.append(starts + sum(map(len, self.moves)))
        self.moves.append(moves)

    def _moves(self, mesh):
        """For each point that the face moves, the shapes that do it and how."""
        if not mesh.moves:
            return np.zeros(1, "<u4"), np.zeros(0, MOVE)
        shapes = np.array(list(mesh.moves))
        offsets = np.stack(list(mesh.moves.values()), axis=1)
        counts = np.abs(offsets).max(axis=2) > SMALLEST_MOVE
        last = np.nonzero(counts.any(axis=1))[0].max() + 1
        points, columns = np.nonzero(counts[:last])
        rows = np.zeros(len(points), MOVE)
        rows["offset"] = np.rint(offsets[points, columns] / self.move_size * 32767)
        rows["shape"] = shapes[columns]
        return np.concatenate([[0], np.cumsum(counts[:last].sum(axis=1))]).astype("<u4"), rows

    def bytes(self):
        sections = [np.concatenate(rows) for rows in (self.points, self.starts, self.moves, self.indices)]
        counts = [len(self.places), len(self.materials), len(self.levels)] + [len(rows) for rows in sections] + [len(self.pieces)]
        head = MARK + struct.pack("<9I", VERSION, *counts)
        head += struct.pack("<7f", *self.low, *self.size, self.move_size)
        head += self.places.astype("<f4").tobytes()
        for material in self.materials:
            head += struct.pack("<16s16sfII", material.color.encode(), material.slope.encode(), material.rough,
                                material.kind, material.piece)
        for dyes in self.pieces:
            every = np.ones((MOST_DYES, 3), "<f4")
            every[:len(dyes)] = dyes
            head += struct.pack("<I", len(dyes)) + every.tobytes()
        head += np.array(self.levels, "<u4").tobytes()
        return head + b"".join(rows.tobytes() for rows in sections)
