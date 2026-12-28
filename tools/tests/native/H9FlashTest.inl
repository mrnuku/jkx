// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/common/gamesys/EffectFlash.h"

constexpr bool FlashDispatchXL( ) {
	int start = 50;
	int end	  = 170;
	if ( jkx::StartScheduledFlash( 49, start, end ) || start != 50 || end != 170 ) {
		return false;
	}
	if ( !jkx::StartScheduledFlash( 64, start, end ) || start != 64 || end != 184 ) {
		return false;
	}
	start = 150;
	end	  = 300;
	return jkx::StartScheduledFlash( 305, start, end ) && start == 305 && end == 455;
}

static_assert( FlashDispatchXL( ) );
static_assert( jkx::FlashScale( 600.0f, 1.0f ) == 0.0f );
static_assert( jkx::FlashScale( 300.0f, 1.0f ) == 0.75f );
static_assert( jkx::FlashScale( 300.0f, 0.5f ) == 0.375f );
static_assert( jkx::FlashScale( 101.0f, 0.49f ) == 0.0f );
static_assert( jkx::FlashScale( 100.0f, -1.0f ) > 0.0f );
static_assert( jkx::PulseFlashWeight( 0, 1.0f ) == 1.0f );
static_assert( jkx::PulseFlashWeight( 60, 1.0f ) == 0.75f );
static_assert( jkx::PulseFlashWeight( 90, 0.5f ) == 0.1875f );
static_assert( jkx::PulseFlashWeight( 120, 1.0f ) == 0.0f );
static_assert( jkx::FlashEcho( false, 160000, 0.5f ) );
static_assert( !jkx::FlashEcho( false, 160001, 0.9f ) );
static_assert( jkx::FlashEcho( true, 250000, 0.8f ) );
static_assert( !jkx::FlashEcho( true, 0, 0.49f ) );
static_assert( jkx::FlashScale( 450.0f, 1.0f, true ) == 0.75f );
static_assert( jkx::FlashScale( 750.0f, 1.0f, true ) > 0.0f );
static_assert( jkx::FlashScale( 750.0f, 1.0f, false ) == 0.0f );
static_assert( jkx::FlashScale( 900.0f, 1.0f, true ) == 0.0f );
static_assert( jkx::FlashInRange( false, true, false, 750 * 750 ) );
static_assert( jkx::FlashInRange( true, false, false, 750 * 750 ) );
static_assert( !jkx::FlashInRange( false, false, false, 601 * 601 ) );
static_assert( !jkx::FlashInRange( false, false, true, 301 * 301 ) );
static_assert( jkx::FlashChannel( 0.5f ) == 127.0f / 255.0f );
static_assert( jkx::FlashChannel( 1.1f ) == 1.0f && jkx::FlashChannel( -0.5f ) == 0.0f );
