// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/ai/Troop.h"

static_assert( jkx::TroopTurretJK3( false, 0, 1 ) );
static_assert( jkx::TroopTurretJK3( false, -1, 1 ) );
static_assert( !jkx::TroopTurretJK3( false, 1, 1 ) );
static_assert( !jkx::TroopTurretJK3( true, -1, 1 ) );
// A lean changes the eye used to acquire the target. RegisterTarget
// stores the head without this horizontal lean, for either lean sign.
static_assert( jkx::TroopHeadJK3( 32.0f, -1.0f, 16 ) == 16.0f );
static_assert( jkx::TroopHeadJK3( 0.0f, -1.0f, -16 ) == 16.0f );
static_assert( !jkx::TroopHearing( 10, 1000, 0, false ) );
static_assert( jkx::TroopHearing( 10, 1000, 1, false ) );
static_assert( jkx::TroopResultSpeedJK3( 4, 16 ) == 250 );
static_assert( jkx::TroopResultSpeedJK3( 4, 0 ) == 0 );
static_assert( !jkx::TroopHearing( 10, 1000, jkx::TroopResultSpeedJK3( 0, 16 ) / 250, false ) );
static_assert( jkx::TroopHearing( 10, 1000, jkx::TroopResultSpeedJK3( 4, 16 ) / 250, false ) );
