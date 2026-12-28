// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/LaserArmPolicy.h"

static_assert( jkx::LaserArmStep( 0.0f ) == 3.0f );
static_assert( jkx::LaserArmStep( 90.0f ) == 9.0f );
static_assert( jkx::LaserHeadPitch( -315.0f ) == 45.0f );
static_assert( jkx::LaserHeadPitch( 315.0f ) == -45.0f );
static_assert( jkx::LaserHeadPitch( -180.0f ) == -180.0f );
static_assert( jkx::LaserArmDeadline( 500, 0.0f ) == 3500 );
static_assert( jkx::LaserArmDeadline( 500, 0.25f ) == 750 );
static_assert( jkx::LaserArmDamage( 750, 750, 0 ) == 5 );
static_assert( jkx::LaserArmDamage( 750, 750, 12 ) == 12 );
static_assert( jkx::LaserArmDamage( 751, 750, 12 ) == 0 );
static_assert( jkx::LaserArmDamage( 0, -1, 0 ) == 0 );

constexpr bool CheckLaserArmCommands( ) {
	float yaw	= 359.0f;
	float pitch = -44.0f;
	return jkx::LaserArmTurn( 1, 3.0f, yaw, pitch ) && yaw == 362.0f && pitch == -44.0f &&
		   jkx::LaserArmTurn( 2, 3.0f, yaw, pitch ) && yaw == 359.0f && jkx::LaserArmTurn( 3, 3.0f, yaw, pitch ) &&
		   pitch == -45.0f && jkx::LaserArmTurn( 4, 150.0f, yaw, pitch ) && pitch == 90.0f && yaw == 359.0f &&
		   !jkx::LaserArmTurn( 0, 3.0f, yaw, pitch ) && !jkx::LaserArmTurn( 8, 3.0f, yaw, pitch );
}

static_assert( CheckLaserArmCommands( ) );
