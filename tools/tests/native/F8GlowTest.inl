// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/ForceGlow.h"
#include "src/game/jkx/mp/EnhancementNetwork.h"

static_assert( jkx::HandGlowSP( false, false, true, false ) == jkx::castGlow_t::Push );
static_assert( jkx::HandGlowSP( true, false, true, false ) == jkx::castGlow_t::Dark );
static_assert( jkx::HandGlowSP( true, false, false, true ) == jkx::castGlow_t::Dark );
static_assert( jkx::HandGlowMP( 999, 1000, 0, true ) == jkx::castGlow_t::Push );
static_assert( jkx::HandGlowMP( 1000, 1000, 0, false ) == jkx::castGlow_t::None );
static_assert( jkx::HandGlowMP( 999, 1000, 1000, false ) == jkx::castGlow_t::Grip );
static_assert( jkx::HandGlowMP( 999, 1000, 1000, true ) == jkx::castGlow_t::None );
static_assert( !jkx::BodyGlowMP( false, 999, 1000, false ) && !jkx::BodyGlowMP( true, 999, 1000, true ) );
static_assert( jkx::BodyGlowMP( true, 999, 1000, false ) && !jkx::BodyGlowMP( true, 1000, 1000, false ) );
static_assert( jkx::ForcePuffLife( -1 ) == 0 && jkx::ForcePuffLife( 0 ) == 1 && jkx::ForcePuffLife( 60 ) == 0.5f );
static_assert( jkx::ForcePuffLife( 119 ) > 0 && jkx::ForcePuffLife( 120 ) == 0 && jkx::ForcePuffOffset( 100 ) == 5.5f );

constexpr bool GlowSampleMP( ) {
	jkx::enhancementSampleMP_t sample{ 2, 0, 1000 };
	sample.state.pushEffectTime = 1601;
	if ( sample.Valid( ) ) {
		return false;
	}
	sample.state.pushEffectTime = 1600;
	sample.seeingUntil			= 3000;
	if ( sample.Valid( ) ) {
		return false;
	}
	sample.seeingUntil = 0;
	if ( !sample.Valid( ) || sample.At( 2, 0, 1599, true ).state.pushEffectTime != 1600 ||
		 sample.At( 2, 0, 1600, true ).state.pushEffectTime || sample.At( 3, 0, 1599, true ).state.pushEffectTime ) {
		return false;
	}
	const jkx::enhancementSampleMP_t before = sample;
	sample.ReadPoseByte( true, 8 );
	if ( !sample.Valid( ) || !sample.Changed( before ) || !sample.state.getupPush || sample.PoseByte( true ) != 8 ) {
		return false;
	}
	sample.state.dodgeUntil = 1300;
	sample.ReadPoseByte( true, 12 );
	if ( !sample.Valid( ) || sample.state.dodgeAnim != 4 || sample.PoseByte( true ) != 12 ||
		 sample.PoseByte( false ) != 4 ) {
		return false;
	}
	sample.ReadPoseByte( false, 12 );
	if ( sample.Valid( ) || sample.state.getupPush ) {
		return false;
	}
	sample.ReadPoseByte( true, 20 );
	return !sample.Valid( );
}

static_assert( GlowSampleMP( ) );

static_assert( jkx::ForceRefractionAlphaJK3MP( 0 ) == 244 );
static_assert( jkx::ForceRefractionAlphaJK3MP( 250 ) == 122 );
static_assert( jkx::ForceRefractionAlphaJK3MP( 500 ) == 10 );
static_assert( jkx::ForceRefractionScaleJK3MP( 0, true ) == 0.2f );
static_assert( jkx::ForceRefractionScaleJK3MP( 0, false ) == 1 );
static_assert( jkx::ForceRefractionScaleJK3MP( 250, true ) == 0.75f );
static_assert( jkx::ForceRefractionScaleJK3MP( 500, true ) == 1 );
static_assert( jkx::ForceRefractionScaleJK3MP( 500, false ) == 0.2f );
