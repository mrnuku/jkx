// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/ai/BoltPolicy.h"
#include "src/game/jkx/combat/BoltPolicy.h"
#include "src/game/jkx/jk3/combat/BoltPolicy.h"
#include "src/game/jkx/jk3/weapon/SpecialContactPolicy.h"

namespace {
static_assert( !jkx::ValidBoltWeights( 0 ) && jkx::ValidBoltWeights( 1 ) );
static_assert( jkx::ValidBoltWeights( 4 ) && !jkx::ValidBoltWeights( 5 ) );
static_assert( jkx::ContactMarkerJK3( true, false, false )[ 3 ] == 'h' );
static_assert( jkx::ContactMarkerJK3( false, true, false )[ 8 ] == 'k' );
static_assert( jkx::ContactMarkerJK3( false, false, jkx::KickLeftJK3( jkx::kickPose_t::AIR_LEFT, true, false ) )[ 1 ] ==
			   'r' );
static_assert( jkx::ContactMarkerJK3( false, false,
									  jkx::KickLeftJK3( jkx::kickPose_t::AIR_LEFT, false, false ) )[ 1 ] == 'l' );
static_assert( jkx::KyleGrabRange( 10000, 8, 72 ) );
static_assert( !jkx::KyleGrabRange( 10000, 8, 72.01f ) );
static_assert( jkx::KyleGrabRange( 10000, -8, 87.99f, true ) );
static_assert( !jkx::KyleGrabRange( 10000, -8, 88, true ) );
static_assert( !jkx::KyleGrabRange( 10001, 0, 0, true ) );
static_assert( !jkx::KyleGrabRange( 10000, 9, 0, true ) );
static_assert( jkx::HowlerDamageRange( 4095, 128 ) );
static_assert( !jkx::HowlerDamageRange( 4096, 128 ) );
static_assert( jkx::HowlerDamageRange( 4096, 256 ) );
static_assert( jkx::HowlerShake( 128 ) == 1 );
static_assert( jkx::HowlerShake( 192 ) == 1.5f );
static_assert( jkx::HowlerShake( 256 ) == 0 );
}
