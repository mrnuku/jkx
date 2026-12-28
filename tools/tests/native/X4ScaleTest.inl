// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ActorScale.h"

// Zero is Raven's untouched axis. Native feet-space includes the root
// translation, and scaling that offset must not also shift the origin.
static_assert( jkx::ActorPositionSP( 24.0f, 0.0f ) == 24.0f );
static_assert( jkx::ActorPositionSP( 24.0f, 1.0f ) == 24.0f );
static_assert( jkx::ActorPositionSP( 24.0f, 1.5f ) == 36.0f );
static_assert( jkx::ActorPositionSP( -16.0f, 0.75f ) == -12.0f );
static_assert( jkx::ActorPositionSP( 0.0f, 1.35f ) == 0.0f );
static_assert( jkx::ActorPositionSP( 8.0f, -1.0f ) == 8.0f );

constexpr bool TestScaledActorJointSP( ) {
	const float source[]   = { 0, -1, 0, 10, 1, 0, 0, -12, 0, 0, 1, 24 };
	float		draw[ 12 ] = { };
	jkx::ScaleActorJointSP( source, draw, 1.5f, 0.75f, 0.0f );
	return draw[ 1 ] == -1.5f && draw[ 3 ] == 15 && draw[ 4 ] == 0.75f && draw[ 7 ] == -9 && draw[ 10 ] == 1 &&
		   draw[ 11 ] == 24;
}

static_assert( TestScaledActorJointSP( ) );
