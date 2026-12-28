// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/Arm.h"
#include "src/game/jkx/mp/Pose.h"

namespace {

constexpr bool ArmTransitionJK3MP( ) {
	jkx::armDamageJK3MP_t damage;
	jkx::armInjuryJK3MP_t injury;
	return !damage.Record( jkx::HL_HAND_LT, 79, true, false ) &&
		   injury.Receive( 1, 2, damage.Record( jkx::HL_ARM_LT, 1, true, false ), 500, 500 ) &&
		   !injury.Active( 1, true ) && injury.Active( 2, true ) == jkx::ARM_LEFT &&
		   !injury.Receive( 2, 2, jkx::ARM_RIGHT, 600, 600 ) && !injury.Active( 2, false ) && !injury.Active( 3, true );
}

static_assert( ArmTransitionJK3MP( ) );
static_assert( jkx::lookTargetJK3MP_t{ 2, 42, 0 }.CanResolve( 2, true, 0 ) );
static_assert( !jkx::lookTargetJK3MP_t{ 2, 42, 0 }.CanResolve( 2, false, 0 ) );
static_assert( !jkx::lookTargetJK3MP_t{ 2, 0, 0 }.CanResolve( 2, true, 0 ) );
static_assert( !jkx::lookTargetJK3MP_t{ 2, 42, 0 }.CanResolve( 3, true, 0 ) );
static_assert( jkx::lookTargetJK3MP_t{ 2, 42, 3 }.CanResolve( 2, false, 3 ) );
static_assert( !jkx::lookTargetJK3MP_t{ 2, 42, 3 }.CanResolve( 2, false, 4 ) );

} // namespace
