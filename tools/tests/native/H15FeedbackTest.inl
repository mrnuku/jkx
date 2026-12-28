// Copyright (C) 2026 JKX
#include "src/game/jkx/gamesys/DamageView.h"
#include "src/game/jkx/mp/hud/Health.h"
#include "src/game/jkx/jk3mp/SaberAttack.h"
#include "src/game/jkx/mp/Pain.h"

static_assert( jkx::DamageAngle( -90, false, false ) == -64 && jkx::DamageAngle( -270, false, true ) == 64 );
static_assert( jkx::DamageAngle( -90, true, false ) == 192 && jkx::DamageAngle( -90, true, true ) == 0 );
static_assert( jkx::DamageDegrees( 255 ) == 360 && jkx::DamageCoordinate( -1, -2 ) == -1 );
static_assert( jkx::DamageCoordinate( 1, 2 ) == 0.5f && jkx::DamageCoordinate( 0.5f, 0 ) == 1 );
static_assert( jkx::DamageBlobFade( 0 ) == 0 && jkx::DamageBlobFade( 250 ) == .5f && jkx::DamageBlobFade( 500 ) == 0 );
static_assert( jkx::DamageBlobChannel( 0, 0 ) == 180 && jkx::DamageBlobChannel( 0, 1 ) == 50 );
static_assert( jkx::DamageBlobChannel( 1, 0 ) == 50 && jkx::DamageBlobChannel( 1, 1 ) == 180 );
static_assert( jkx::DamageBlobChannel( 2, 0 ) == 180 && jkx::DamageBlobChannel( 2, 1 ) == 180 );
static_assert( jkx::DamageEventSP( 501, 500, 1, false, false ) && !jkx::DamageEventSP( 500, 500, 1, false, false ) );
static_assert( !jkx::DamageEventSP( 501, 500, 0, false, false ) && !jkx::DamageEventSP( 501, 500, 1, false, true ) );

constexpr bool CheckDamageTotalsMP( ) {
	jkx::damageFeedbackMP_t hit;
	hit.Add( 0, 9, 600, false );
	if ( hit.Feedback( 600, true, false ) || hit.DamageType( ) != 1 ) {
		return false;
	}
	hit.Add( 255, 0, 601, false );
	return hit.count == 255 && hit.DamageType( ) == 2 && hit.Feedback( 601, true, false ) && hit.count == 0 &&
		   hit.DamageType( ) == 0;
}

static_assert( CheckDamageTotalsMP( ) );

static_assert( jkx::EffectiveHealthMP( 0, 100 ) == 0 );
static_assert( jkx::EffectiveHealthMP( 25, 100 ) == 50 );
static_assert( jkx::EffectiveHealthMP( 70, 10 ) == 80 );
static_assert( jkx::HealthGreenMP( 30 ) == 0 && jkx::HealthGreenMP( 45 ) == .5f && jkx::HealthGreenMP( 60 ) == 1 );
static_assert( jkx::HealthBlueMP( 66 ) == 0 && jkx::HealthBlueMP( 77 ) == 1.f / 3 && jkx::HealthBlueMP( 99 ) == 1 );
static_assert( jkx::DamageKick( 100, 1 ) == 5 && jkx::DamageKick( 80, 14 ) == 7 );
static_assert( jkx::DamageKick( 39, 9 ) == 9 && jkx::DamageKick( 40, 100 ) == 10 );
static_assert( jkx::DamageDeflection( -1 ) == 0 && jkx::DamageDeflection( 0 ) == 0 );
static_assert( jkx::DamageDeflection( 50 ) == .5f && jkx::DamageDeflection( 100 ) == 1 );
static_assert( jkx::DamageDeflection( 300 ) == .5f && jkx::DamageDeflection( 500 ) == 0 );
static_assert( jkx::KataGestureMP( 6, jkx::LS_READY, false, true, true, 0, 0, 0 ) == jkx::LS_DUAL_SPIN_PROTECT );
static_assert( jkx::KataForInputMP( 6, jkx::LS_READY, false, true, true, 0, 0, 0, 49 ) == jkx::LS_NONE );
static_assert( jkx::KataGestureMP( 6, jkx::LS_READY, false, true, true, 0, 1, 0 ) == jkx::LS_NONE );
// SaberSpecial.inl needs a recognized gesture before it can flash low Force.
static_assert( jkx::ForwardGestureMP( 1, false, true, true, false, 0, 0 ) == jkx::LS_A_LUNGE );
static_assert( jkx::ForwardGestureMP( 1, false, true, false, false, 0, 0 ) == jkx::LS_NONE );
static_assert( jkx::saberAltAttackPowerFB == 25 );
static_assert( !jkx::DualJumpAttackJK3MP( 6, jkx::LS_READY, 1, 0, true, true, 0, false, 0 ) );
