// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/Locomotion.h"

static_assert( !jkx::CombatMove( false, false, 1, 1 ) );
static_assert( !jkx::CombatMove( false, false, 0, 1 ) );
static_assert( jkx::CombatMove( false, false, 1, 2 ) );
static_assert( jkx::CombatMove( true, false, 0, 0 ) && jkx::CombatMove( false, true, 0, 0 ) );
static_assert( jkx::MoveCommandByte( -1.001f ) == -127 && jkx::MoveCommandByte( 1.001f ) == 127 );
static_assert( jkx::MoveCommandByte( 0.5f ) == 63 && jkx::MoveCommandByte( -0.5f ) == -64 );
static_assert( jkx::AccelerateNPC( 0, 90, 90, 0 ) == 90 && jkx::AccelerateNPC( 0, 90, 90, 15 ) == 15 );
static_assert( jkx::AccelerateNPC( 0, 91, 90, 15 ) == 91 && jkx::AccelerateNPC( 300, 20, 90, 15 ) == 20 );
static_assert( jkx::DesiredNPCSpeed( 300, 79, 10, true ) == 300 && jkx::DesiredNPCSpeed( 300, 80, 10, true ) == 24 );
static_assert( jkx::DesiredNPCSpeed( 300, 80, 1, true ) == 16 && jkx::DesiredNPCSpeed( 300, 80, 1, false ) == 300 );
static_assert( jkx::TurnSpeedNPC( 101, 45, 99 ) == 75 && jkx::TurnSpeedNPC( 101, 45, 100 ) == 101 );
static_assert( jkx::TurnSpeedNPC( 101, 45.01f, 100 ) == 0 );
static_assert( jkx::SeekSpeedJK3( 300, 12, 24 ) == 150 && jkx::SeekSpeedJK3( 300, 12, 0 ) == 300 );
