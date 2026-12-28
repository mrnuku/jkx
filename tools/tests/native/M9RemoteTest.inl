// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/camera/SecurityPolicy.h"

// A grounded droid reserves jump for exit in either campaign. Manual block
// is Outcast's alternative only for views that cannot exit that way.
static_assert( jkx::RemoteViewExitSP( true, true, true, false ) == jkx::SECURITY_JUMP );
static_assert( jkx::RemoteViewExitSP( false, true, true, false ) == jkx::SECURITY_JUMP );
static_assert( jkx::RemoteViewExitSP( true, true, false, true ) == jkx::SECURITY_IDLE );
static_assert( jkx::RemoteViewExitSP( true, false, true, false ) == jkx::SECURITY_IDLE );
static_assert( jkx::RemoteViewExitSP( true, false, false, true ) == jkx::SECURITY_LEAVE );
static_assert( jkx::RemoteViewExitSP( false, false, true, true ) == jkx::SECURITY_IDLE );
