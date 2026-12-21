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
