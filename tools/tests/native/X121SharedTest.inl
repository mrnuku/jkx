// Copyright (C) 2026 JKX
#include "src/game/jkx/script/Motion.h"

// SP protects both key types and running sequences. JK3MP protects every
// pickup and omits the running-task gate. Neither frees a player slot.
static_assert( jkx::RemoveMoverBlocker( false, false, false, false, true, false, false ) );
static_assert( !jkx::RemoveMoverBlocker( false, false, false, false, true, true, false ) );
static_assert( !jkx::RemoveMoverBlocker( true, false, false, false, true, false, false ) );
static_assert( !jkx::RemoveMoverBlocker( false, false, false, false, false, false, true ) );
static_assert( jkx::RemoveMoverBlocker( true, false, false, false, false, false, true ) );
static_assert( !jkx::RemoveMoverBlocker( true, true, true, true, false, false, false ) );
static_assert( !jkx::RemoveMoverBlocker( false, false, true, false, false, false, false ) );
static_assert( jkx::RemoveMoverBlocker( false, false, true, true, false, false, false ) );
static_assert( jkx::OpenScriptPortal( false, true, false, true ) );
static_assert( !jkx::OpenScriptPortal( false, true, true, true ) );
static_assert( !jkx::OpenScriptPortal( false, false, false, true ) );
static_assert( !jkx::OpenScriptPortal( true, true, false, true ) );
