// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/ViewWeapon.h"

static_assert( jkx::WorldMuzzleSound( false, true ) && !jkx::WorldMuzzleSound( false, false ) );
static_assert( !jkx::WorldMuzzleSound( true, true ) && !jkx::WorldMuzzleSound( true, false ) );

constexpr jkx::weaponMotion_t evenStep = jkx::CalculateWeaponMotion( false, false, 200, 1, 0, 150, -16 );
constexpr jkx::weaponMotion_t oddStep  = jkx::CalculateWeaponMotion( false, true, 200, 1, 0, 300, -16 );
static_assert( evenStep.pitch == 1.5f && oddStep.pitch == evenStep.pitch );
static_assert( evenStep.roll == -oddStep.roll && oddStep.yaw == -2.0f );
static_assert( evenStep.height == -4.0f && oddStep.height == -2.0f );
static_assert( jkx::CalculateWeaponMotion( true, true, 200, 1, 0, 450, -16 ).height == 0 );
static_assert( jkx::CalculateWeaponMotion( true, true, 200, 1, 0, 0, 0 ).roll == -1 );
static_assert( jkx::CalculateWeaponMotion( true, false, 160, 0, 1, 0, 0 ).pitch == 2 );
static_assert( jkx::CalculateWeaponMotion( false, false, 160, 0, 1, 0, 0 ).pitch < 0.21f );
static_assert( jkx::WeaponFovOffset( true, 90 ) == 0 && jkx::WeaponFovOffset( false, 90 ) == -1 );
static_assert( jkx::ChargeShake( true, 1000 ) == 0.6f && jkx::ChargeShake( false, 1001 ) == 0.1f );
static_assert( jkx::ChargeShake( false, 500 ) == 0.075f && jkx::ChargeShake( true, -1 ) == 0 );
static_assert( jkx::ChargeDiameter( 1, 0, true ) == 10.5f && jkx::ChargeDiameter( 0, 1, false ) == 3 );

static_assert( jkx::HandAttack( false, true, 4, false ) && !jkx::HandAttack( false, false, 5, false ) );
static_assert( jkx::HandAttack( true, false, 12, false ) && !jkx::HandAttack( true, true, 12, false ) );
static_assert( jkx::HandAttack( true, true, 10, false ) && jkx::HandAttack( true, false, 0, true ) );
static_assert( jkx::RaiseHandFrame( true, 0 ) == 10 && jkx::RaiseHandFrame( false, 3 ) == 14 );
static_assert( jkx::RaiseHandFrame( true, 4 ) == 0 );

// Use nonconsecutive animation IDs so a hand frame can never be mistaken
// for a clip index. Both titles use the same arena raise and attack rules.
constexpr jkx::handFramePair_t arenaRaise = jkx::RaiseHandPair( 17, 21, 0, 1 );
static_assert( arenaRaise.firstClip == 17 && arenaRaise.firstFrame == 4 );
static_assert( arenaRaise.secondClip == 21 && arenaRaise.secondFrame == 0 );
static_assert( jkx::RaiseHandPair( 17, 21, 2, 3 ).secondFrame == 2 );
constexpr jkx::handFramePair_t campaignFire = jkx::AttackHandPair( false, 8, 12, 5, 6 );
static_assert( campaignFire.firstClip == 12 && campaignFire.firstFrame == 5 );
static_assert( campaignFire.secondClip == 8 && campaignFire.secondFrame == 0 );
constexpr jkx::handFramePair_t arenaFire = jkx::AttackHandPair( true, 8, 12, 5, 6 );
static_assert( arenaFire.firstClip == 8 && arenaFire.secondClip == 8 );
static_assert( jkx::AttackHandPair( true, 8, 12, 5, 5 ).secondFrame == 5 );
static_assert( jkx::AttackHandPair( true, 8, 12, 6, 4 ).firstFrame == 4 );

constexpr bool CheckHandHolster( ) {
	jkx::handHolster_t state;
	return state.Update( 1, true ) == 6 && state.Update( 11, true ) == 6 && state.Update( 12, true ) == 7 &&
		   state.Update( 23, true ) == 8 && state.Update( 34, true ) == 9 && state.Update( 45, true ) == 10 &&
		   state.Update( 144, false ) == 10 && state.Update( 145, false ) == 0;
}

static_assert( CheckHandHolster( ) );
static_assert( jkx::DischargeShakeJK2MP( jkx::weapon_t::WP_BRYAR_PISTOL, true, 0, false ).amplitude == 0.4f );
static_assert( jkx::DischargeShakeJK2MP( jkx::weapon_t::WP_DEMP2, true, 3001, false ).amplitude == 6.0f );
static_assert( jkx::DischargeShakeJK2MP( jkx::weapon_t::WP_BOWCASTER, false, 500, true ).duration == 250 );
static_assert( jkx::DischargeShakeJK2MP( jkx::weapon_t::WP_REPEATER, false, 0, true ).duration == 0 );
static_assert( jkx::DischargeShakeJK2MP( jkx::weapon_t::WP_FLECHETTE, true, 0, true ).amplitude == 3.0f );
