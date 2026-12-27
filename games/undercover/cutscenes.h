// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
#pragma once
#include "ppc_recomp_shared.h"
#include <atomic>
extern std::atomic<bool> undercover_skip_cutscenes;         // Skip Cutscenes: With a Button
void cutscenes_frame();                                     // once per frame of the main loop
