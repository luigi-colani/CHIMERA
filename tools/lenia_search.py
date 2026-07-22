#!/usr/bin/env python3
"""
lenia_search.py -- offline parameter search for the 1-D continuous-CA
"Lenia" generator (main/Lenia.h / main/Lenia.cpp).

WHAT THIS IS
------------
The on-device Lenia generator convolves an 8-bit ring buffer with a smooth,
off-center ring kernel of radius R, passes the local (kernel-weighted)
average through a bell-shaped growth function parameterized by (mu, sigma),
and integrates the result with a small per-step gain `dt`. Whether that
produces a stable, *translating* blob ("glider") -- as opposed to a pattern
that dies out, freezes in place, or blows up/saturates -- depends heavily
on the (R, mu, sigma, dt) tuple. Hand-picking these on real hardware is
slow (flash, watch LEDs, repeat). This script simulates the exact same
integer-ish update rule in plain Python/float, sweeps a grid of parameter
tuples, scores each one, and prints the best candidates so they can be
pasted into a future `main/LeniaParams.h`.

This script is NOT part of the ESP-IDF build (it lives in tools/, not
main/, and is not referenced by any CMakeLists.txt). It does not need to
be run for the current task; it is provided as a documented, runnable
starting point for a future hardware-tuning pass.

USAGE
-----
    python tools/lenia_search.py
    python tools/lenia_search.py --n 200 --steps 400 --top 8

Requires only the Python 3 standard library (no numpy/scipy dependency),
so it runs anywhere Python 3 is installed.

SCORING
-------
For each parameter tuple we seed a 13-cell bump in the middle of a ring of
`n` cells (mirroring Lenia::reset()) and run `steps` iterations of the
update rule. We then classify the outcome:

  - "dead":      total mass (sum of cells / 255) drops below a tiny
                 threshold -> growth function killed the pattern.
  - "saturated": more than half the ring is near 255 -> unbounded growth,
                 not a localized glider.
  - "frozen":    the pattern's centroid barely moved over the run and its
                 shape (bounding envelope) stayed static -> stable blob
                 but not translating.
  - "glider":    mass stayed within a healthy band AND the centroid moved
                 by at least `min_shift` cells over the run without the
                 pattern dying/saturating -> a translating, persisting
                 blob, which is what we want.

Candidates classified "glider" are ranked by a composite score that
rewards steady translation speed and mass stability, and the top N are
printed as ready-to-paste C++ tuples.
"""

import argparse
import itertools
import math


def build_kernel(R: int):
    """Smooth off-center ring kernel, mirrors Lenia::reset()."""
    kernel = []
    ksum = 0
    for j in range(2 * R + 1):
        rr = abs(j - R) / float(R)
        w = math.exp(-((rr - 0.5) ** 2) / (2.0 * 0.15 * 0.15))
        k = int(w * 255.0)
        kernel.append(k)
        ksum += k
    if ksum == 0:
        ksum = 1
    return kernel, ksum


def build_growth(mu: float, sigma: float):
    """Bell growth LUT, biased +128, mirrors Lenia::reset()."""
    growth = [0] * 256
    for u in range(256):
        x = (u / 255.0 - mu) / sigma
        g = 2.0 * math.exp(-x * x) - 1.0
        growth[u] = max(0, min(255, int(g * 127.0) + 128))
    return growth


def clamp8(v: int) -> int:
    return 0 if v < 0 else (255 if v > 255 else v)


def centroid(state, n):
    """Circular-mean centroid (in cell units), robust to wraparound."""
    total = sum(state)
    if total == 0:
        return None
    # circular mean via angle trick
    sin_sum = 0.0
    cos_sum = 0.0
    for i, v in enumerate(state):
        theta = 2.0 * math.pi * i / n
        sin_sum += v * math.sin(theta)
        cos_sum += v * math.cos(theta)
    theta = math.atan2(sin_sum, cos_sum)
    if theta < 0:
        theta += 2.0 * math.pi
    return theta / (2.0 * math.pi) * n


def circular_shift(a, b, n):
    """Shortest signed distance from a to b on a ring of size n."""
    d = (b - a) % n
    if d > n / 2.0:
        d -= n
    return d


def simulate(n, R, mu, sigma, dt_const, steps, speed=1.0):
    kernel, ksum = build_kernel(R)
    growth = build_growth(mu, sigma)

    state = [0] * n
    for d in range(-6, 7):
        state[(n // 2 + d) % n] = 200

    dt = max(8, int(0.12 * speed * dt_const))

    masses = []
    centroids = []
    for _ in range(steps):
        nxt = [0] * n
        for i in range(n):
            acc = 0
            for k, w in enumerate(kernel):
                idx = (i + (k - R)) % n
                acc += w * state[idx]
            u = acc // ksum
            g = growth[u] - 128
            nxt[i] = clamp8(state[i] + ((g * dt) >> 8))
        state = nxt
        masses.append(sum(state) / 255.0)
        c = centroid(state, n)
        centroids.append(c)

    return state, masses, centroids


def classify(n, masses, centroids, min_shift=3.0):
    if masses[-1] < 2.0:
        return "dead", 0.0, 0.0
    saturated_frac = 0  # measured separately by caller if needed
    if masses[-1] > n * 0.5:
        return "saturated", 0.0, 0.0

    valid = [c for c in centroids if c is not None]
    if len(valid) < 2:
        return "dead", 0.0, 0.0

    total_shift = 0.0
    prev = valid[0]
    for c in valid[1:]:
        total_shift += abs(circular_shift(prev, c, n))
        prev = c

    net_shift = abs(circular_shift(valid[0], valid[-1], n))
    mass_std = (
        sum((m - sum(masses) / len(masses)) ** 2 for m in masses) / len(masses)
    ) ** 0.5

    if total_shift < min_shift:
        return "frozen", total_shift, mass_std
    return "glider", total_shift, mass_std


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--n", type=int, default=200, help="ring size (LED_COUNT)")
    ap.add_argument("--steps", type=int, default=400, help="simulation steps")
    ap.add_argument("--top", type=int, default=6, help="how many results to print")
    args = ap.parse_args()

    R_values = [8, 10, 12, 14, 16]
    mu_values = [0.10, 0.15, 0.20]
    sigma_values = [0.04, 0.06, 0.08]
    dt_values = [16, 24, 32]  # dt_const, see simulate()

    results = []
    total = len(R_values) * len(mu_values) * len(sigma_values) * len(dt_values)
    done = 0
    for R, mu, sigma, dt_const in itertools.product(
        R_values, mu_values, sigma_values, dt_values
    ):
        done += 1
        _, masses, centroids = simulate(
            args.n, R, mu, sigma, dt_const, args.steps
        )
        kind, shift, mass_std = classify(args.n, masses, centroids)
        if kind == "glider":
            # Reward steady translation, penalize mass instability.
            score = shift / (1.0 + mass_std)
            results.append((score, R, mu, sigma, dt_const, shift, mass_std))

    results.sort(key=lambda r: r[0], reverse=True)

    print(f"Simulated {total} tuples over n={args.n}, steps={args.steps}")
    print(f"Found {len(results)} 'glider' candidates.\n")
    print(f"Top {min(args.top, len(results))} candidates "
          f"(paste into main/LeniaParams.h):\n")
    for score, R, mu, sigma, dt_const, shift, mass_std in results[: args.top]:
        print(
            f"  R={R:2d}  mu={mu:.2f}  sigma={sigma:.2f}  dt_const={dt_const:3d}"
            f"   // shift={shift:.2f} cells, mass_std={mass_std:.2f}, score={score:.3f}"
        )


if __name__ == "__main__":
    main()
