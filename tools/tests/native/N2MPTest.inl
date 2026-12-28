// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/Steering.h"
#include "src/game/jkx/jk3mp/ai/Steering.h"
static_assert( jkx::DoorTriggerAllowsJK3MP( false, false, 1 ) );
static_assert( jkx::DoorTriggerAllowsJK3MP( true, true, 0 ) );
static_assert( !jkx::DoorTriggerAllowsJK3MP( true, true, 1 ) );
static_assert( !jkx::DoorTriggerAllowsJK3MP( true, false, 0 ) );

namespace {
static_assert( jkx::NPCSpeedJK3MP( true, false, 300, 90 ) == 390.0f );
static_assert( jkx::NPCSpeedJK3MP( false, false, 300, 90 ) == 300.0f );
static_assert( jkx::NPCSpeedJK3MP( false, true, 127, 90 ) == 64.0f );
static_assert( jkx::NPCSpeedJK3MP( false, true, 127, 48 ) == 48.0f );
static_assert( jkx::CheckAhead( 1, 200, 200, 16, false, false ) );
static_assert( jkx::CheckAhead( .75f, 48, 64, 16, false, false ) );
static_assert( !jkx::CheckAhead( .75f, -49, 64, 16, false, false ) );
static_assert( jkx::CheckAhead( .75f, 49, 64, 16, false, true ) );
static_assert( !jkx::CheckAhead( .24f, 0, 64, 16, true, false ) );
static_assert( jkx::CheckAhead( .25f, 0, 64, 16, true, false ) );
static_assert( !jkx::CheckAhead( .25f, 0, 64, 16, false, false ) );
static_assert( jkx::DodgeSide( false, 0 ) == 0 );
static_assert( jkx::DodgeSide( true, -50 ) == 0 );
static_assert( jkx::DodgeSide( true, -49 ) == 1 );
static_assert( jkx::DodgeSide( true, 50 ) == 1 );
static_assert( jkx::DodgeSide( true, 51 ) == -1 );
static_assert( jkx::SidestepArc( 50, 50 ) == 135 );
static_assert( jkx::SidestepArc( 100, 50 ) == 45 );
static_assert( jkx::Sidestep( 1, 1, 32, 48, 0 ) == 1 );
static_assert( jkx::Sidestep( .5f, .5f, 96, 48, 0 ) == 1 );
static_assert( jkx::Sidestep( .5f, .5f, 95, 48, 0 ) == 0 );
static_assert( jkx::Sidestep( .5f, .75f, 96, 48, 0 ) == -1 );
static_assert( jkx::Sidestep( .75f, 1, 96, 48, 1 ) == 0 );
static_assert( jkx::Sidestep( 1, 1, 96, 48, -1 ) == -1 );
static_assert( jkx::BlockedLimit( true, false ) == 5 );
static_assert( jkx::BlockedLimit( false, false ) == 30 );
static_assert( jkx::BlockedLimit( false, true ) == 5 );
static_assert( !jkx::AdvanceCreatureJK3MP( true, 32, 160 * 160 ) );
static_assert( jkx::AdvanceCreatureJK3MP( true, 32, 161 * 161 ) );
static_assert( !jkx::AdvanceCreatureJK3MP( false, 32, 80 * 80 ) );
static_assert( jkx::AdvanceCreatureJK3MP( false, 32, 81 * 81 ) );
}
