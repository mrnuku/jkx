// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/JediDirection.h"
#include "../../../src/game/jkx/sp/ai/JediWall.h"

static_assert( jkx::JediStrafeCommand( 120, 60, true, true ) == -127 );
static_assert( jkx::JediStrafeCommand( 121, 60, true, true ) == 0 );
static_assert( jkx::JediStrafeCommand( 0, 60, false, true ) == 127 );
static_assert( jkx::JediStrafeCommand( 1, 359, false, true ) == 0 );
static_assert( jkx::JediWallSurfaceSP( false, 0.0f ) && !jkx::JediWallSurfaceSP( false, 0.01f ) );
static_assert( jkx::JediWallSurfaceSP( true, 0.4f ) && !jkx::JediWallSurfaceSP( true, 0.401f ) );
static_assert( !jkx::JediWallSurfaceSP( true, -0.01f ) );
static_assert( jkx::JediWallBlockedJK3( 0.99f, -0.999f ) );
static_assert( !jkx::JediWallBlockedJK3( 1.0f, -1.0f ) && !jkx::JediWallBlockedJK3( 0.5f, -0.998f ) );

struct pursuitDraws_t {
	int count = 0;

	constexpr int operator( )( int bound ) {
		count++;
		return bound - 1;
	}
};

static constexpr bool CheckPursuitTimers( ) {
	pursuitDraws_t draws;
	int			   forward	   = 0;
	int			   back		   = 0;
	int			   neutral	   = 0;
	int			   lastForward = 0;
	int			   lastBack	   = 0;
	if ( jkx::JediForwardCommand( draws, 100, -42, forward, back, neutral ) != -42 || back != 1100 ||
		 jkx::JediForwardCommand( draws, 1100, 0, forward, back, neutral ) != -127 ||
		 jkx::JediForwardCommand( draws, 1100, 127, forward, back, neutral ) || back || neutral != 3100 ) {
		return false;
	}
	if ( jkx::JediForwardCommand( draws, 3101, -42, forward, back, neutral, true, &lastForward, &lastBack ) != -42 ||
		 back != 5101 || lastBack != 7101 ||
		 jkx::JediForwardCommand( draws, 5101, -42, forward, back, neutral, true, &lastForward, &lastBack ) != -127 ||
		 jkx::JediForwardCommand( draws, 7101, -42, forward, back, neutral, true, &lastForward, &lastBack ) != -42 ||
		 draws.count != 4 ) {
		return false;
	}
	int left	  = 0;
	int right	  = 0;
	int center	  = 0;
	int lastLeft  = 0;
	int lastRight = 0;
	return jk2::JediLateralCommand( draws, 200, -127, left, right, center, &lastLeft, &lastRight ) == -127 &&
		   left == 1700 && lastLeft == 3700 && !lastRight &&
		   jk2::JediLateralCommand( draws, 1701, -32, left, right, center, &lastLeft, &lastRight ) == -32 &&
		   jk2::JediLateralCommand( draws, 3701, -127, left, right, center, &lastLeft, &lastRight ) == -127 &&
		   left == 5201 && draws.count == 8;
}

static_assert( CheckPursuitTimers( ) );
