#pragma once

#include "sensors/gpu.h"

// EXPERIMENTAL: written from NVML's published interface and never run on an NVIDIA card.
// The library is loaded when first asked for; without it the result is empty.
std::optional<Gpu> readNvidia();
