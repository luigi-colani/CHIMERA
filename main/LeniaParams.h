#pragma once
// Verified 1-D Lenia glider parameters — from tools/lenia_search.py
// (n=200, steps=300; best candidate: persistent translating blob, stable mass).
// R is fixed by Lenia::R (kernel-array size); keep them equal.
#define LENIA_R       12
#define LENIA_MU      0.10f
#define LENIA_SIGMA   0.06f
#define LENIA_DT_GAIN 8.0f     // per-step gain: dt ~= LENIA_DT_GAIN * speed (clamped 4..16)
