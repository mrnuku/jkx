// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/HiltState.h"

static_assert( jkx::ShowHiltsJK3MP( true, false, false, false, true ) );
static_assert( !jkx::ShowHiltsJK3MP( false, false, false, false, true ) );
static_assert( !jkx::ShowHiltsJK3MP( true, true, false, false, true ) );
static_assert( !jkx::ShowHiltsJK3MP( true, false, true, false, true ) );
static_assert( !jkx::ShowHiltsJK3MP( true, false, false, true, true ) );
static_assert( !jkx::ShowHiltsJK3MP( true, false, false, false, false ) );

// Luke's hilt supplies green. The two Jedi and the trainer author overrides.
static_assert( jkx::NPCBladeColorJK3MP( 0, "", "", "green" )[ 0 ] == 'g' );
static_assert( jkx::NPCBladeColorJK3MP( 0, "yellow", "", "red" )[ 0 ] == 'y' );
static_assert( jkx::NPCBladeColorJK3MP( 0, "orange", "", "red" )[ 0 ] == 'o' );
static_assert( jkx::NPCBladeColorJK3MP( 1, "red", "purple", "green" )[ 0 ] == 'p' );
static_assert( jkx::NPCBladeColorJK3MP( 1, "red", "", "green" )[ 0 ] == 'b' );
