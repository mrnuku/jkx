// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/NPCFire.h"

static_assert( jkx::AnimationFlashJK3SP( false, "primary", "alternate" )[ 0 ] == 'p' );
static_assert( jkx::AnimationFlashJK3SP( true, "primary", "alternate" )[ 0 ] == 'a' );
static_assert( jkx::AnimationFlashJK3SP( true, "primary", "" )[ 0 ] == 'p' );
static_assert( !jkx::AnimationFlashJK3SP( false, "", "alternate" )[ 0 ] );

static_assert( jkx::NavGoalFireSP( true, false, false, false, true ) );
static_assert( jkx::NavGoalFireSP( true, false, false, true, false ) );
static_assert( !jkx::NavGoalFireSP( true, false, false, false, false ) );
static_assert( !jkx::NavGoalFireSP( false, false, false, true, true ) );
static_assert( !jkx::NavGoalFireSP( true, true, false, true, true ) );
static_assert( !jkx::NavGoalFireSP( true, false, true, true, true ) );

static_assert( jkx::NPCWeaponThink( false, false, false, false ) );
static_assert( jkx::NPCWeaponThink( false, false, true, true ) );
static_assert( !jkx::NPCWeaponThink( false, false, true, false ) );
static_assert( !jkx::NPCWeaponThink( true, false, false, true ) );
static_assert( !jkx::NPCWeaponThink( false, true, false, false ) );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK2SP, 9, 300, 1, 2 ) == 109 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK2SP, 10, 300, 1, 2 ) == 10 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK2SP, 1, 5, 1, 1 ) == 5 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK2SP, 9, 5, 1, 1 ) == 5 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK2SP, 10, 5, 1, 1 ) == 10 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK3SP, 6, 5, 2, 8 ) == 5 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK3SP, 6, 0, 2, 8 ) == 0 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK3SP, 8, 5, 2, 8 ) == 8 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK3SP, 1, 300, 2, 8 ) == 21 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK3SP, 2, 300, 2, 8 ) == 42 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK3SP, 8, 300, 2, 8 ) == 8 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK3SP, 999, 300, 2, 8 ) == 999 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK3SP, -1, 300, 2, 8 ) == -1 );
static_assert( jkx::NPCRefillAmmo( jkx::gameVariant_t::JK3MP, 0, 300, 2, 8 ) == 0 );
static_assert( jkx::NPCShotCost( 3, 5, true ) == 3 );
static_assert( jkx::NPCShotCost( 0, 5, true ) == 5 );
static_assert( jkx::NPCShotCost( 3, 5, false ) == 5 );
static_assert( jkx::NPCShotCost( 7, 5, true ) == 5 );
