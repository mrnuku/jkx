// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/MarkState.h"

constexpr bool MarkFallRestore( ) {
	struct tick_t {
		int deadline;

		constexpr int GetInt( const char * ) const {
			return deadline;
		}

		constexpr void SetInt( const char *, int value ) {
			deadline = value;
		}
	};

	tick_t actor{ 0 };
	if ( jkx::MarkDeathTick( actor, 0, 0, 2000, 1000 ) || jkx::MarkDeathTick( actor, 1, 2, 2000, 1000 ) ||
		 actor.deadline || !jkx::MarkDeathTick( actor, 1, 1, 2000, 1000 ) ||
		 jkx::MarkDyingSP( true, false, true, false, false ) ) {
		return false;
	}
	// The script releases the body just after a saved corpse tick.
	tick_t restored = actor;
	return restored.deadline == 1100 && !jkx::MarkDeathTick( restored, 1, 1, 2000, 1001 ) &&
		   jkx::MarkDeathTick( restored, 1, 1, 2000, 1100 ) && restored.deadline == 1200 &&
		   !jkx::MarkDeathTick( restored, 1, 1, -1, 1200 ) && !jkx::MarkDeathTick( restored, 1, 1, 2000, 2000 );
}

static_assert( MarkFallRestore( ) );

static_assert( !jkx::MarkTransitionComplete( 0, 0, 0, 100 ) );
static_assert( !jkx::MarkTransitionComplete( 3, 4, 90, 100 ) );
static_assert( !jkx::MarkTransitionComplete( 3, 3, -1, 100 ) );
static_assert( !jkx::MarkTransitionComplete( 3, 3, 101, 100 ) );
static_assert( jkx::MarkTransitionComplete( 3, 3, 100, 100 ) );

static_assert( jkx::MarkDyingSP( false, false, true, false, false ) );
static_assert( !jkx::MarkDyingSP( true, false, true, false, false ) );
static_assert( !jkx::MarkDyingSP( false, true, false, false, false ) );
static_assert( !jkx::MarkDyingSP( true, true, false, false, false ) );
static_assert( !jkx::MarkDyingSP( true, false, false, false, true ) );
static_assert( !jkx::MarkDyingSP( true, false, false, true, false ) );
static_assert( jkx::MarkDyingSP( true, false, false, false, false ) );
static_assert( jkx::MarkDeathExplosion( false, false ) );
static_assert( !jkx::MarkDeathExplosion( true, false ) && jkx::MarkDeathExplosion( true, true ) );
static_assert( !jkx::MarkSecondDeathPose( 5 ) && jkx::MarkSecondDeathPose( 6 ) );
static_assert( jkx::MarkBarrel( false, false, false, 3 ) == 4 && jkx::MarkBarrel( false, false, false, 4 ) == 1 );
static_assert( jkx::MarkBarrel( false, false, true, 3 ) == 1 && jkx::MarkBarrel( false, true, true, 3 ) == 5 );
static_assert( jkx::MarkBarrel( true, false, false, 3 ) == 1 );
