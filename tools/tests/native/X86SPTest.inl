// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/ai/Mechanical.h"
#include "src/game/jkx/sp/force/ThrowActor.h"
#include "src/game/jkx/force/ThrowImpulse.h"

constexpr bool CheckAssassinShieldJK3( ) {
	int armor = 250;
	if ( jkx::BubbleArmorJK3( 35, armor, true, false, false, false, false ) != 0 || armor != 215 ) {
		return false;
	}
	if ( jkx::BubbleArmorJK3( 15, armor, true, false, false, false, true ) != 15 || armor != 0 ) {
		return false;
	}
	// The zero armor interval before recharge does not remove intrinsic immunities.
	if ( jkx::BubbleArmorJK3( 40, armor, false, true, false, false, false ) != 0 ||
		 jkx::BubbleArmorJK3( 15, armor, false, false, true, false, false ) != 4 ) {
		return false;
	}
	armor = 120;
	if ( jkx::BubbleArmorJK3( 25, armor, true, false, false, true, false ) != 0 || armor != 120 ) {
		return false;
	}
	return jkx::BubbleArmorJK3( 140, armor, true, false, false, false, false ) == 20 && armor == 0;
}

static_assert( CheckAssassinShieldJK3( ) );
static_assert( jkx::BubbleChargeJK3( 250 ) == 250 );
static_assert( jkx::BubbleIntensityJK3( jkx::BubbleChargeJK3( 100 ) ) == 1 );
static_assert( jkx::BubbleIntensityJK3( 250 ) == 150 );
static_assert( jkx::ThrowSpeedSP( 1000, 10, 0 ) == 50 && jkx::ThrowSpeedSP( 1000, 10, 400 ) == 25 );
static_assert( jkx::ThrowHoldSP( 10 ) == 50 );
static_assert( jkx::ThrowVerticalScaleSP( true, true, true ) == 1.5f );
static_assert( jkx::ThrowVerticalScaleSP( true, false, true ) == 0.8f );
