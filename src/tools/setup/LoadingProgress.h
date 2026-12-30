// Copyright (C) 2026 JKX
#pragma once

namespace jkxSetup {
// Called on the main thread once InitGame has finished. Both counters
// represent completed work. A zero item total means indeterminate.
bool ShowLoadingProgress( const char *map, int step, int total, const char *item, int stage, int stages );
void CloseLoadingProgress( );
}
