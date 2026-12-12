"""Reads and writes .glb files (glTF 2.0) with nothing but Python."""
import json
import struct
from array import array

MAGIC, VERSION = 0x46546C67, 2
JSON_CHUNK, BINARY_CHUNK = 0x4E4F534A, 0x004E4942
TYPES = {5120: "b", 5121: "B", 5122: "h", 5123: "H", 5125: "I", 5126: "f"}
WIDTHS = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT2": 4, "MAT3": 9, "MAT4": 16}
MOST = {"b": 127, "B": 255, "h": 32767, "H": 65535}


class BadFile(ValueError):
    """The file cannot be read at all. The text says why."""


class Glb:
    def __init__(self, data):
        if len(data) < 20 or struct.unpack_from("<I", data)[0] != MAGIC:
            raise BadFile("This is not a .glb file. Export as glTF 2.0 with the format 'glTF Binary (.glb)'.")
        version, length = struct.unpack_from("<II", data, 4)
        if version != VERSION:
            raise BadFile(f"This is glTF version {version}; version 2 is needed.")
        if length > len(data):
            raise BadFile("The file ends too early. Copy or export it again.")
        self.json, self.binary, at = None, b"", 12
        while at + 8 <= length:
            size, kind = struct.unpack_from("<II", data, at)
            chunk = data[at + 8:at + 8 + size]
            if kind == JSON_CHUNK and self.json is None:
                try:
                    self.json = json.loads(chunk)
                except ValueError as error:
                    raise BadFile("The description inside the file is damaged. Export it again.") from error
            elif kind == BINARY_CHUNK:
                self.binary = bytes(chunk)
            at += 8 + size
        if not isinstance(self.json, dict):
            raise BadFile("The file has no description inside. Export it again.")

    def list(self, name):
        return self.json.get(name, [])

    def values(self, index):
        """All numbers of an accessor in a row, and how many belong together."""
        record = self.json["accessors"][index]
        kind, width = TYPES[record["componentType"]], WIDTHS[record["type"]]
        count = record["count"]
        if "bufferView" in record:
            found = self._read(record["bufferView"], record.get("byteOffset", 0), kind, width, count)
        else:
            found = array(kind, bytes(count * width * array(kind).itemsize))
        if "sparse" in record:
            sparse = record["sparse"]
            indices, values = sparse["indices"], sparse["values"]
            places = self._read(indices["bufferView"], indices.get("byteOffset", 0),
                                TYPES[indices["componentType"]], 1, sparse["count"])
            moved = self._read(values["bufferView"], values.get("byteOffset", 0), kind, width, sparse["count"])
            for number, place in enumerate(places):
                found[place * width:(place + 1) * width] = moved[number * width:(number + 1) * width]
        if record.get("normalized"):
            found = array("f", [max(value / MOST[kind], -1.0) for value in found])
        return found, width

    def rows(self, index):
        found, width = self.values(index)
        return [tuple(found[at:at + width]) for at in range(0, len(found), width)]

    def view(self, index):
        record = self.json["bufferViews"][index]
        if record.get("buffer", 0) != 0 or "uri" in self.json["buffers"][0]:
            raise BadFile("The file needs other files next to it. Export everything into one .glb.")
        start = record.get("byteOffset", 0)
        return self.binary[start:start + record["byteLength"]], record.get("byteStride")

    def _read(self, view, offset, kind, width, count):
        data, stride = self.view(view)
        item = array(kind).itemsize
        stride = stride or item * width
        if count and offset + stride * (count - 1) + item * width > len(data):
            raise BadFile("The file is damaged: it points to data that is not there. Export it again.")
        found = array(kind)
        if stride == item * width:
            found.frombytes(data[offset:offset + stride * count])
        else:
            for number in range(count):
                found.frombytes(data[offset + number * stride:offset + number * stride + item * width])
        return found


def pack(description, binary):
    """The bytes of a .glb file."""
    text = json.dumps(description, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    binary = bytes(binary) + b"\0" * (-len(binary) % 4)
    size = 12 + 8 + len(text) + 8 + len(binary)
    return b"".join((struct.pack("<III", MAGIC, VERSION, size), struct.pack("<II", len(text), JSON_CHUNK), text,
                     struct.pack("<II", len(binary), BINARY_CHUNK), binary))
