// Copyright (C) 2026 JKX
#pragma once
#include "SetupUI.h"

namespace jkxSetup {
void Startup( );
void PrepareSelection( );
bool ValidSource( idStr &folder, bool academy );
bool Repair( const char *title );
const Settings *Active( );
const char *Root( );
const char *InstallRoot( );
} // namespace jkxSetup
