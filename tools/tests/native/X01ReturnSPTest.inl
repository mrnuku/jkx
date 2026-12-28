// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/DeathDrops.h"
#include "src/game/jkx/weapon/SaberPickup.h"

static_assert( jkx::NPCBladeColorKeyJK3( 1 )[ 5 ] == 'C' );
static_assert( jkx::NPCBladeColorKeyJK3( 2 )[ 5 ] == '2' );
static_assert( jkx::MarkAmmoDropSP( false, 1, true )[ 14 ] == 'b' );
static_assert( jkx::MarkAmmoDropSP( true, 1, true )[ 14 ] == 'p' );
static_assert( jkx::MarkAmmoDropSP( false, 2, true )[ 14 ] == 'm' );
static_assert( jkx::MarkAmmoDropSP( true, 2, true )[ 14 ] == 'm' );
