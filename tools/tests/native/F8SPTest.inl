// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/Gesture.h"
#include "src/game/jkx/jk3sp/force/Policy.h"

constexpr bool ForceClipMatches( const char *actual, const char *expected ) {
	while ( *actual && *actual == *expected ) {
		++actual;
		++expected;
	}
	return *actual == *expected;
}

static_assert( ForceClipMatches( jkx::GripReleaseSP( false ), "BOTH_FORCELIGHTNING_RELEASE" ) );
static_assert( ForceClipMatches( jkx::GripReleaseSP( true ), "BOTH_FORCEGRIP_RELEASE" ) );
static_assert( jkx::ReleaseGestureSP( true, false, false ) );
static_assert( !jkx::ReleaseGestureSP( false, false, false ) );
static_assert( !jkx::ReleaseGestureSP( true, true, false ) );
static_assert( !jkx::ReleaseGestureSP( true, false, true ) );
static_assert( jkx::HealLegRecoverySP( true, true, false, false ) );
static_assert( !jkx::HealLegRecoverySP( true, false, false, false ) );
static_assert( !jkx::HealLegRecoverySP( false, true, false, false ) );
static_assert( jkx::HealLegRecoverySP( false, false, true, false ) );
static_assert( !jkx::HealLegRecoverySP( true, true, false, true ) );
static_assert( !jkx::DrainHoldJK3( true, false ) );
static_assert( jkx::DrainHoldJK3( true, true ) );
static_assert( jkx::DrainHoldJK3( false, false ) );
