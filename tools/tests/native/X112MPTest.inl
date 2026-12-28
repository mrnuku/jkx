// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaView.h"

static_assert( jkx::BobSpeedMP( 271 ) == 270 && jkx::BobSpeedMP( 220 ) == 220 );
static_assert( jkx::StepChangeMP( 2 ) == 0 && jkx::StepChangeMP( 2.5f ) == 4 && jkx::StepChangeMP( 7 ) == 8 );
static_assert( jkx::StepChangeMP( 11 ) == 12 && jkx::StepChangeMP( 15 ) == 16 && jkx::StepChangeMP( 40 ) == 16 );
static_assert( jkx::ChaseElapsedMP( 0, 100 ) == -1 && jkx::ChaseElapsedMP( 101, 100 ) == -1 );
static_assert( jkx::ChaseElapsedMP( 100, 100 ) == 0 && jkx::ChaseElapsedMP( 100, 116 ) == 16 );
static_assert( jkx::HeldRangeJK3MP( false, 90 ) == 90 && jkx::HeldRangeJK3MP( true, 90 ) == 120 );
static_assert( !jkx::CombatCameraMP( false, false, false, true, true ) );
static_assert( jkx::CombatCameraMP( false, true, false, false, false ) );
static_assert( jkx::CombatCameraMP( true, false, false, true, false ) );
static_assert( jkx::CombatCameraMP( true, false, false, false, true ) );

constexpr bool MasterMusicX112MP( ) {
	jkx::masterMusicMP_t music;
	music.Start( 100 );
	if ( !music.Update( 100 ) || music.level != 3 || music.Update( 5100 ) || !music.Update( 5101 ) ||
		 music.level != 4 || music.Update( 5301 ) || !music.Update( 5500 ) || music.level != 5 ) {
		return false;
	}
	music.Start( 5600 );
	if ( !music.Update( 5600 ) || music.level != 3 ) {
		return false;
	}
	for ( int i = 0; i < 7; ++i ) {
		if ( !music.Update( 10601 + i * 201 ) ) {
			return false;
		}
	}
	return music.level == 10 && !music.Update( 15000 );
}

static_assert( MasterMusicX112MP( ) );
