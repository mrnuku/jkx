// Copyright (C) 2026 JKX
#include "src/game/jkx/common/entity/PortalAim.h"
#include "src/game/jkx/entity/PortalPolicy.h"

static constexpr bool PortalDirectionRoundTrip( int first, int end ) {
	for ( int i = first; i < end; ++i ) {
		const jkx::portalDirection_t direction = jkx::PortalByteToDir( i );
		if ( jkx::PortalDirToByte( direction.x, direction.y, direction.z ) != i ) {
			return false;
		}
	}
	return true;
}

// Bound each constant evaluation while covering the full Raven direction table.
static_assert( PortalDirectionRoundTrip( 0, 27 ) );
static_assert( PortalDirectionRoundTrip( 27, 54 ) );
static_assert( PortalDirectionRoundTrip( 54, 81 ) );
static_assert( PortalDirectionRoundTrip( 81, 108 ) );
static_assert( PortalDirectionRoundTrip( 108, 135 ) );
static_assert( PortalDirectionRoundTrip( 135, 162 ) );
static_assert( jkx::PortalDirToByte( 1, 0, 0 ) == 52 && jkx::PortalDirToByte( -1, 0, 0 ) == 143 );
static_assert( jkx::PortalDirToByte( 0, 1, 0 ) == 32 && jkx::PortalDirToByte( 0, -1, 0 ) == 104 );
static_assert( jkx::PortalDirToByte( 0, 0, 1 ) == 5 && jkx::PortalDirToByte( 0, 0, -1 ) == 84 );
static_assert( jkx::PortalDirToByte( 2, -3, 4 ) == 135 && jkx::PortalDirToByte( 4, -6, 8 ) == 135 );
// Directions 42 and 43 differ only in Z. Equal dot products retain the first index.
static_assert( jkx::PortalDirToByte( 1, 1, 0 ) == 42 );
static_assert( jkx::PortalDirToByte( 0, 0, 0 ) == 0 );
static_assert( jkx::PortalByteToDir( 0 ).x == -0.525731f && jkx::PortalByteToDir( 0 ).z == 0.850651f );
static_assert( jkx::PortalByteToDir( 161 ).z == -0.425325f );
static_assert( jkx::PortalByteToDir( -1 ).x == 0 && jkx::PortalByteToDir( -1 ).y == 0 &&
			   jkx::PortalByteToDir( -1 ).z == 0 );
static_assert( jkx::PortalByteToDir( 162 ).x == 0 && jkx::PortalByteToDir( 162 ).y == 0 &&
			   jkx::PortalByteToDir( 162 ).z == 0 );

static_assert( jkx::PortalIsMirror( 0, 0, 0 ) );
static_assert( !jkx::PortalIsMirror( 0.0001f, 0, 0 ) && !jkx::PortalIsMirror( 0, -0.0001f, 0 ) &&
			   !jkx::PortalIsMirror( 0, 0, 0.0001f ) );

static_assert( jkx::PORTAL_LINK_MS == 100 );
static_assert( jkx::PortalAutoCycle( false, false, true ) );
static_assert( !jkx::PortalAutoCycle( false, true, true ) && !jkx::PortalAutoCycle( false, false, false ) );
static_assert( !jkx::PortalAutoCycle( true, false, true ) );
static_assert( jkx::PortalWait( 0.25f, 4.0f ) == 250 && jkx::PortalWait( 0, 1.5f ) == 1500 );
static_assert( jkx::PortalWait( -1, 0 ) == 0 );
static_assert( jkx::PortalSpeed( false, 3, 0 ) == 25 && jkx::PortalSpeed( false, 6, 0 ) == 75 );
static_assert( jkx::PortalSpeed( false, 0, 75 ) == 75 );
static_assert( jkx::PortalSpeed( true, 3, 0 ) == 25 && jkx::PortalSpeed( true, 6, 0 ) == 0 );
static_assert( jkx::PortalRoll( 90 ) == 64 && jkx::PortalRoll( -45 ) == -32 );
static_assert( jkx::PortalRotation( 64, 75, true, 2000, 1 ) == 150 );
static_assert( jkx::PortalRotation( 64, 0, false, 2000, 1 ) == 90 );
static_assert( jkx::PortalRotation( 64, 0, true, 2000, -1 ) == 86 );
static_assert( jkx::PortalRotation( jkx::PortalRoll( 30 ), 0, false, 0, 0 ) == 29 );
