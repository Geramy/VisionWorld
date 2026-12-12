"""Smooth paths through keyed points."""
import numpy as np


def spline(times, values):
    """Natural cubic spline through the keys; returns f(t) for arrays of t."""
    x, y = np.asarray(times, float), np.asarray(values, float)
    if y.ndim == 1:
        y = y[:, None]
    n = len(x)
    h = np.diff(x)
    A, B = np.eye(n), np.zeros_like(y)
    for i in range(1, n - 1):
        A[i, i - 1:i + 2] = h[i - 1], 2 * (h[i - 1] + h[i]), h[i]
        B[i] = 6 * ((y[i + 1] - y[i]) / h[i] - (y[i] - y[i - 1]) / h[i - 1])
    M = np.linalg.solve(A, B)

    def f(t):
        t = np.clip(np.atleast_1d(np.asarray(t, float)), x[0], x[-1])
        i = np.clip(np.searchsorted(x, t, 'right') - 1, 0, n - 2)
        d, e, H = (t - x[i])[:, None], (x[i + 1] - t)[:, None], h[i][:, None]
        return (M[i] * e ** 3 + M[i + 1] * d ** 3) / (6 * H) + (y[i] / H - M[i] * H / 6) * e + (y[i + 1] / H - M[i + 1] * H / 6) * d
    return f
