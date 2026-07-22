#pragma once
#include <stdint.h>
// Placeholder for a future quantized 1-D Neural Cellular Automata.
// Train offline (PyTorch/JAX), quantize to int8, and paste the weight table here.
// Layout (planned): perception (state + signed neighbor diff) -> hidden(ReLU) -> state delta.
static const int8_t NCA_WEIGHTS[1] = { 0 };
static const int    NCA_CHANNELS   = 8;
