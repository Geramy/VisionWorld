"""The little geometry that the check needs, without numpy."""
import math


def subtract(a, b):
    return tuple(x - y for x, y in zip(a, b))


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def length(a):
    return math.sqrt(dot(a, a))


def angle(a, b):
    """In degrees."""
    size = length(a) * length(b)
    return math.degrees(math.acos(max(-1.0, min(1.0, dot(a, b) / size)))) if size else 0.0


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def local_matrix(node):
    """The 4 x 4 matrix of a node of glTF, as rows."""
    if "matrix" in node:
        m = node["matrix"]
        return [[m[row + 4 * column] for column in range(4)] for row in range(4)]
    x, y, z, w = node.get("rotation", (0, 0, 0, 1))
    sx, sy, sz = node.get("scale", (1, 1, 1))
    tx, ty, tz = node.get("translation", (0, 0, 0))
    return [[(1 - 2 * (y * y + z * z)) * sx, 2 * (x * y - z * w) * sy, 2 * (x * z + y * w) * sz, tx],
            [2 * (x * y + z * w) * sx, (1 - 2 * (x * x + z * z)) * sy, 2 * (y * z - x * w) * sz, ty],
            [2 * (x * z - y * w) * sx, 2 * (y * z + x * w) * sy, (1 - 2 * (x * x + y * y)) * sz, tz],
            [0, 0, 0, 1]]


def multiply(a, b):
    return [[sum(a[row][k] * b[k][column] for k in range(4)) for column in range(4)] for row in range(4)]


def place(matrix):
    return tuple(matrix[row][3] for row in range(3))


def axis(matrix, column):
    return tuple(matrix[row][column] for row in range(3))
