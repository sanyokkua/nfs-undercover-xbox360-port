// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
// For tests/host_test.py: what game.cpp takes from cutscenes.cpp, which needs the translated program.
#include "../../cutscenes.h"

std::atomic<bool> undercover_skip_cutscenes{false};
