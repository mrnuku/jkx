// Copyright (C) 2026 JKX
constexpr bool RocketPullMaskTest( ) {
	jkx::enhancementSampleMP_t caster = { };
	caster.life						  = 1;
	caster.time						  = 100;
	caster.state.dodgeAnim			  = 4;
	caster.state.dodgeUntil			  = 250;
	caster.state.getupPush			  = true;
	jkx::enhancementSampleMP_t before = caster;
	caster.state.pullEffect			  = true;
	if ( !caster.Changed( before ) || caster.PoseByte( false ) != 4 || caster.PoseByte( true ) != 44 ) {
		return false;
	}
	before.ReadPoseByte( true, caster.PoseByte( true ) );
	if ( !before.Valid( ) || before.Changed( caster ) || before.At( 2, 0, 100, true ).state.pullEffect ) {
		return false;
	}
	before.ReadPoseByte( false, 32 );
	return !before.Valid( ) && !before.state.pullEffect;
}

static_assert( RocketPullMaskTest( ) );
static_assert( jkx::rocketLock_t::BreakLockJK3MP( true, 600, 600 ) );
static_assert( !jkx::rocketLock_t::BreakLockJK3MP( true, 600, 601 ) );
static_assert( !jkx::rocketLock_t::BreakLockJK3MP( false, 1100, 600 ) );
static_assert( !jkx::rocketLock_t::IgnoreTarget( true, true, true ) );
static_assert( jkx::rocketLock_t::IgnoreTarget( true, false, true ) );
static_assert( jkx::rocketLock_t::IgnoreTarget( true, true, false ) );

#include "src/game/jkx/sp/weapon/RocketLock.h"
static_assert( !jkx::RocketAcquireSP( 800, 300 ) && jkx::RocketAcquireSP( 801, 300 ) );
static_assert( jkx::rocketLock_t::FreezeWedges( false, false ) && !jkx::rocketLock_t::FreezeWedges( true, false ) );
static_assert( jkx::rocketLock_t::FreezeWedges( true, true ) );

constexpr bool RocketSlackSPTest( ) {
	bool temporary = false;
	return jkx::RocketMissSP( 600, 16, 500, temporary ) == 600 && jkx::RocketMissSP( 600, 16, 501, temporary ) == -1 &&
		   jkx::RocketMissSP( 1200, 16, 501, temporary ) == 1200 && temporary &&
		   jkx::RocketMissSP( 1200, 16, 517, temporary ) == 1216 &&
		   jkx::RocketMissSP( 1984, 16, 1301, temporary ) == 2000 &&
		   jkx::RocketMissSP( 2000, 16, 1317, temporary ) == -1;
}

static_assert( RocketSlackSPTest( ) );
