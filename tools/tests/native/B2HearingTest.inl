// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ai/BotHearing.h"
#include "../../../src/game/jkx/mp/Animation.h"

static constexpr bool BotHearingStrideMP( ) {
	int	 cycle	 = 58;
	bool crossed = false;
	if ( jkx::SplashMP( cycle, 16, true, true, 200, false, true, false, &crossed ) || !crossed ) {
		return false;
	}
	return !jkx::SplashMP( cycle, 16, false, true, 200, false, true, true, &crossed ) && !crossed;
}

static constexpr bool BotHearingEventsMP( ) {
	jkx::botHearingMP_t player;
	player.Track( 0 );
	if ( player.Heard( 0, 0, false ) ) {
		return false;
	}
	player.AddEvent( jkx::botSoundMP_t::Attack );
	player.Track( 10 );
	if ( !player.Heard( 10, 999999, false ) || player.Heard( 10, 1000000, false ) ) {
		return false;
	}
	player.Track( 11 );
	if ( player.Heard( 11, 1, false ) ) {
		return false;
	}
	player.AddEvent( jkx::botSoundMP_t::Step );
	player.Track( 12 );
	if ( !player.Heard( 12, 512, false ) || player.Heard( 12, 128.1f, true ) || !player.Heard( 12, 128, true ) ) {
		return false;
	}
	player.AddEvent( jkx::botSoundMP_t::Other );
	player.Track( 13 );
	return player.Heard( 13, 256, false ) && !player.Heard( 13, 257, false );
}

static constexpr bool BotHearingPriorityMP( ) {
	jkx::botHearingMP_t player;
	player.Footstep( 100 );
	player.Force( 120, true );
	if ( !player.Heard( 219, 512, false ) || player.Heard( 220, 257, false ) ) {
		return false;
	}
	player.AddEvent( jkx::botSoundMP_t::Other );
	player.Track( 399 );
	if ( !player.Heard( 399, 64, true ) || player.Heard( 399, 65, true ) || player.Heard( 400, 0, false ) ) {
		return false;
	}
	player.Force( 400, false );
	return player.Heard( 499, 256, false ) && !player.Heard( 499, 257, false ) && !player.Heard( 500, 1, false );
}

static constexpr bool BotHearingBurstMP( ) {
	jkx::botHearingMP_t player;
	// A shot followed by a switch before the tracker runs exposes the shot.
	player.AddEvent( jkx::botSoundMP_t::Attack );
	player.AddEvent( jkx::botSoundMP_t::Other );
	player.Track( 100 );
	if ( !player.Heard( 100, 512, false ) || player.Heard( 100, 513, false ) ) {
		return false;
	}
	// A later pickup cannot change the snapshot until the next tracker pass.
	player.AddEvent( jkx::botSoundMP_t::Other );
	if ( player.Heard( 100, 513, false ) ) {
		return false;
	}
	player.Track( 101 );
	return player.Heard( 101, 249999.75f, true ) && !player.Heard( 101, 250000, true ) &&
		   !player.Heard( 102, 1, false );
}

static_assert( jkx::BotPickupEventMP( false, false, false ) );
static_assert( jkx::BotPickupEventMP( false, false, true ) );
static_assert( !jkx::BotPickupEventMP( true, false, false ) );
static_assert( !jkx::BotPickupEventMP( true, false, true ) );
static_assert( !jkx::BotPickupEventMP( false, true, false ) );
static_assert( jkx::BotPickupEventMP( false, true, true ) );
static_assert( BotHearingBurstMP( ) );
static_assert( BotHearingEventsMP( ) );
static_assert( BotHearingPriorityMP( ) );
static_assert( BotHearingStrideMP( ) );
