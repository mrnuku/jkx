// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/SaberStance.h"

constexpr bool SaberPoseMatches( const char *clip, const char *expected ) {
	while ( *clip && *clip == *expected ) {
		++clip;
		++expected;
	}
	return *clip == *expected;
}

static_assert( jkx::ReadyStyle( jkx::gameVariant_t::JK2MP, 0 ) == 1 );
static_assert( jkx::ReadyStyle( jkx::gameVariant_t::JK2SP, 0 ) == 2 );
static_assert( jkx::ReadyStyle( jkx::gameVariant_t::JK3SP, 4 ) == 2 );
static_assert( jkx::ReadyStyle( jkx::gameVariant_t::JK3MP, 5 ) == 1 );
static_assert( jkx::ReadyStyle( jkx::gameVariant_t::JK3SP, 6 ) == 6 );
static_assert( jkx::ReadyStyle( jkx::gameVariant_t::JK3MP, 7 ) == 7 );
static_assert( SaberPoseMatches( jkx::StandingSaberLegs( jkx::gameVariant_t::JK2MP, 3, "custom", false ),
								 "BOTH_STAND2" ) );
static_assert( SaberPoseMatches( jkx::StandingSaberLegs( jkx::gameVariant_t::JK3MP, 3, "custom", false ), "custom" ) );
static_assert( SaberPoseMatches( jkx::StandingSaberLegs( jkx::gameVariant_t::JK3SP, 3, "custom", false ),
								 "BOTH_SABERSLOW_STANCE" ) );
static_assert( SaberPoseMatches( jkx::StandingSaberLegs( jkx::gameVariant_t::JK2SP, 2, "custom", true ),
								 "BOTH_SABERPULL" ) );
static_assert( !jkx::HiltGestureKey( jkx::TAUNT_BOW, false, false ) );
static_assert( SaberPoseMatches( jkx::HiltGestureKey( jkx::TAUNT_BOW, false, true ), "bowAnim" ) );
static_assert( !jkx::HiltGestureKey( jkx::TAUNT_FLOURISH, false, true ) );
static_assert( jkx::HiltGesture( jkx::TAUNT_TAUNT, "custom", { "default", -1 } ).blades == 0 );
static_assert( jkx::HiltGesture( jkx::TAUNT_GLOAT, "custom", { "default", 1 } ).blades == 0 );
static_assert( jkx::HiltGesture( jkx::TAUNT_FLOURISH, "custom", { } ).blades == 1 );
static_assert( jkx::HiltGesture( jkx::TAUNT_MEDITATE, "custom", { } ).blades == -1 );
static_assert( jkx::HiltGesture( jkx::TAUNT_TAUNT, nullptr, { "default", -1 } ).blades == -1 );
