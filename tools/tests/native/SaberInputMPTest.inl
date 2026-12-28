// Copyright (C) 2026 JKX
#include "src/game/jkx/jk2mp/SaberAttack.h"
#include "src/game/jkx/jk3mp/SaberAttack.h"
#include "src/game/jkx/mp/MovementSpeed.h"

#include "src/game/jkx/mp/SaberChain.h"

constexpr jkx::saberMoveName_t TestNeutralCommandJK2MP( unsigned seed, int style ) {
	return jkx::SaberKataDoneMP( false, style, 0, false, jkx::LS_READY, jkx::LS_NONE, seed )
			   ? jkx::LS_NONE
			   : jkx::NeutralCommandJK2MP( seed );
}

// Medium and strong consume a kata draw before the neutral cut. The
// synchronized seed wraps without depending on signed overflow.
static_assert( TestNeutralCommandJK2MP( 100, 1 ) == jkx::LS_A_BL2TR );
static_assert( TestNeutralCommandJK2MP( 100, 2 ) == jkx::LS_A_L2R );
static_assert( TestNeutralCommandJK2MP( 100, 3 ) == jkx::LS_A_L2R );
static_assert( TestNeutralCommandJK2MP( 65636, 3 ) == jkx::LS_A_L2R );
static_assert( jkx::RearSaberAttack( 7, true, true ) == jkx::LS_A_BACKSTAB );
static_assert( jkx::RearSaberAttack( 6, true, true ) == jkx::LS_A_BACK_CR );
static_assert( jkx::MirrorCutJK3MP( jkx::LS_A_L2R, 6, false, false ) == jkx::LS_DUAL_LR );
static_assert( jkx::MirrorCutJK3MP( jkx::LS_S_R2L, 6, false, false ) == jkx::LS_DUAL_LR );
static_assert( jkx::MirrorCutJK3MP( jkx::LS_A_BACK_CR, 6, false, false ) == jkx::LS_DUAL_FB );
static_assert( jkx::MirrorCutJK3MP( jkx::LS_A_T2B, 6, false, false ) == jkx::LS_DUAL_FB );
static_assert( jkx::MirrorCutJK3MP( jkx::LS_A_TL2BR, 6, false, false ) == jkx::LS_NONE );
static_assert( jkx::MirrorCutJK3MP( jkx::LS_A_T2B, 6, true, false ) == jkx::LS_NONE );
static_assert( jkx::MirrorCutJK3MP( jkx::LS_A_T2B, 6, false, true ) == jkx::LS_NONE );
static_assert( jkx::MirrorCutJK3MP( jkx::LS_A_T2B, 7, false, false ) == jkx::LS_NONE );
static_assert( jkx::HeldMoveAllowedMP( jkx::LS_DUAL_FB, 6, true ) );
static_assert( !jkx::HeldMoveAllowedMP( jkx::LS_DUAL_FB, 6, false ) );
static_assert( !jkx::HeldMoveAllowedMP( jkx::LS_DUAL_LR, 7, true ) );
static_assert( jkx::HeldMoveAllowedMP( jkx::LS_STAFF_SOULCAL, 7, true ) );
static_assert( !jkx::HeldMoveAllowedMP( jkx::LS_STAFF_SOULCAL, 7, false ) );
static_assert( jkx::KataMotionJK3MP( jkx::LS_STAFF_SOULCAL, 2850, 0 ).lift == 0 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_STAFF_SOULCAL, 2750, 0 ).forward == 64 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_STAFF_SOULCAL, 2650, 0 ).lift == 250 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_STAFF_SOULCAL, 2649, 0 ).lift == 0 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_STAFF_SOULCAL, 699, -12 ).forward == 0 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_STAFF_SOULCAL, 699, 90 ).forward == 90 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_STAFF_SOULCAL, 251, 90 ).up == -127 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_STAFF_SOULCAL, 250, 90 ).up == 0 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_A2_SPECIAL, 2301, 0 ).forward == 127 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_A2_SPECIAL, 900, 0 ).forward == 0 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_A2_SPECIAL, 899, 0 ).forward == 127 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_A3_SPECIAL, 1000, 0 ).forward == 0 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_A3_SPECIAL, 1699, 0 ).forward == 127 );
static_assert( jkx::KataMotionJK3MP( jkx::LS_DUAL_SPIN_PROTECT, 1600, 50 ).forward == 0 );

namespace {
constexpr bool ReplayAttackInputMP( ) {
	const jkx::saberSpeedMP_t launch{ 300, 1000, true, false, false, jkx::LS_A_LUNGE };
	const jkx::saberSpeedMP_t corrected{ 200, 700, true, false, false, jkx::LS_DUAL_FB };
	int						  forward  = -127;
	const jkx::saberSpeedMP_t original = jkx::ReplaySaberSpeedMP( 400, 250, false, true, { }, launch );
	if ( !jkx::SpecialSaberInput( original.move, original.start, original.end, 400, forward ) || forward != 127 ) {
		return false;
	}
	const jkx::saberSpeedMP_t held = jkx::ReplaySaberSpeedMP( 400, 250, false, true, corrected, launch );
	return jkx::SpecialSaberInput( held.move, held.start, held.end, 400, forward, true ) && !forward &&
		   !jkx::SpecialSaberInput( held.move, held.start, held.end, 400, forward, false ) &&
		   !jkx::SpecialSaberInput( held.move, held.start, held.end, held.end, forward, true ) &&
		   jkx::ReplaySaberSpeedMP( 400, 250, true, true, { }, launch ).move == jkx::LS_NONE &&
		   jkx::ReplaySaberSpeedMP( 400, 250, false, false, { }, launch ).move == jkx::LS_NONE;
}

static_assert( ReplayAttackInputMP( ) );
}
