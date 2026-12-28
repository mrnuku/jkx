// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/vehicle/Fighter.h"

static_assert( jkx::FighterDisabledJK3MP( true, false, false, 0 ) );
static_assert( jkx::FighterDisabledJK3MP( false, true, false, 0 ) );
static_assert( !jkx::FighterDisabledJK3MP( false, false, true, 0x32 ) );
static_assert( jkx::FighterDisabledJK3MP( false, false, true, 0x3f ) );
static_assert( !jkx::FighterDisabledJK3MP( false, false, false, 0x3f ) );

// A nose loss can take away steering but by itself does not induce roll.
static_assert( !jkx::FighterNoYawJK3MP( 20, 0 ) && jkx::FighterNoYawJK3MP( 20, 0x40 ) );
static_assert( jkx::FighterSpinJK3MP( 20, 0x40 ) == 0.0f );
static_assert( jkx::FighterSpinJK3MP( 1, 0x0d ) == 4.0f );
static_assert( jkx::FighterSpinJK3MP( 1, 0x32 ) == -4.0f );
static_assert( jkx::FighterSpinJK3MP( 4, 0x32 ) == -16.0f );
static_assert( jkx::FighterSpinJK3MP( 5, 0x2b ) == 8.0f );
static_assert( jkx::FighterSpinJK3MP( 6, 0x3f ) == 4.0f );

// Heavy indicators take precedence even when destruction set both bits.
static_assert( jkx::FighterNoseRateJK3MP( 0x11 ) == 50.0f );
static_assert( jkx::FighterNoseRateJK3MP( 1 ) == 20.0f );
static_assert( jkx::FighterWingsJK3MP( 0x4c ) == 37.5f );
static_assert( jkx::FighterWingsJK3MP( 0x84 ) == -37.5f );
static_assert( jkx::FighterWingsJK3MP( 0xcc ) == 0.0f );

// Equal-speed craft receive different impulses. Only the server pushes the victim.
static_assert( jkx::FighterBounceDirectionJK3MP( 50, -50, false ) == 0.0f );
static_assert( jkx::FighterBounceDirectionJK3MP( 20, -50, false ) == -15.0f );
static_assert( jkx::FighterBounceDirectionJK3MP( 50, -50, true ) == 1.0f );
static_assert( jkx::FighterPushJK3MP( 400, 0, 100, false, false, false ) == 1.0f );
static_assert( jkx::FighterPushJK3MP( 400, 400, 100, true, false, false ) == 0.0f );
static_assert( jkx::FighterPushJK3MP( 400, 400, 100, true, false, true ) == 80.0f );
static_assert( jkx::FighterPushJK3MP( 400, 400, 100, true, true, true ) == 800.0f );
static_assert( jkx::FighterBounceJK3MP( 100, 2, 60, false ) == 90.0f );
static_assert( jkx::FighterBounceJK3MP( 400, 2, -60, true ) == -11.25f );

constexpr bool FighterReflectionJK3MPTest( ) {
	float pitch	  = 89.0f;
	float impulse = 20.0f;
	jkx::FighterDecayJK3MP( pitch, impulse, 1.0f, true );
	if ( pitch != 90.0f || impulse != -22.0f ) {
		return false;
	}
	impulse = -10.0f;
	jkx::FighterDecayJK3MP( pitch, impulse, 1.0f, true );
	return pitch == 90.0f && impulse == 0;
}

static_assert( FighterReflectionJK3MPTest( ) );
