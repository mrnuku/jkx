// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/Lob.h"

static_assert( jkx::LOB_ATTEMPTS == 7 );
static_assert( jkx::LobAimError( 0, 3 ) == -6.0f );
static_assert( jkx::LobAimError( 32767, 3 ) == 6.0f );
static_assert( jkx::LobAimError( 32767, 6 ) == 0.0f );
static_assert( jkx::LobSpeed( 0 ) == 300.0f );
static_assert( jkx::LobSpeed( 1 ) == 200.0f );
static_assert( jkx::LobSpeed( 2 ) == 400.0f );
static_assert( jkx::LobSpeed( 3 ) == 500.0f );
static_assert( jkx::LobSpeed( 4 ) == 600.0f );
static_assert( jkx::LobSpeed( 5 ) == 700.0f );
static_assert( jkx::LobSpeed( 6 ) == 800.0f );
static_assert( jkx::LobSpeed( 0, 0 ) == 300.0f );
static_assert( jkx::LobSpeed( 0, 50 ) == 100.0f );
static_assert( jkx::LobSpeed( 0, 1500 ) == 1500.0f );
static_assert( jkx::LobSpeed( 1, 1500 ) == 200.0f );
static_assert( jkx::LobSpeed( 6, 1500 ) == 700.0f );
static_assert( jkx::LobNextSample( 0, 499 ) == 499 );
static_assert( jkx::LobNextSample( 0, 501 ) == 500 );
static_assert( jkx::LobNextSample( 500, 501 ) == 501 );
static_assert( jkx::LobNextSample( 500, 1000 ) == 1000 );
static_assert( jkx::LobAccepted( true, -1.0f, 9000.0f ) );
static_assert( !jkx::LobAccepted( false, 0.7f, 1.0f ) );
static_assert( !jkx::LobAccepted( false, 1.0f, 4096.0f ) );
static_assert( jkx::LobAccepted( false, 0.71f, 4095.0f ) );

static constexpr bool CheckLobFallback( ) {
	jkx::lobFallback_t fallback;
	return !fallback.Replace( 16777216.0f, false, false ) && fallback.Replace( 9000.0f, false, false ) &&
		   !fallback.Replace( 9000.0f, false, false ) && !fallback.Replace( 11000.0f, true, true ) &&
		   fallback.Replace( 12000.0f, true, false ) && !fallback.Replace( 10000.0f, false, false ) &&
		   fallback.Replace( 8000.0f, true, true ) && fallback.nearest == 8000.0f;
}

static_assert( CheckLobFallback( ) );
