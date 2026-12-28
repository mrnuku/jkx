// Copyright (C) 2026 JKX
#include "JumpAttack.h"
#include "../../weapon/WeaponSaber.h"

namespace jkx {
// The clip's local minimum records PMF_FIX_MINS without a new save or wire
// field. The origin remains at the actor's usual feet throughout the attack.
static bool CheckDualForwardJumpDuck( idPlayer &actor, idClipModel &hull, idVec3 &origin, const idVec3 &gravity,
									  int mask, float &minimum ) {
	jkxWeaponSaber *saber	  = actor.weapon && actor.weapon->IsType( jkxWeaponSaber::Type )
									? static_cast<jkxWeaponSaber *>( actor.weapon )
									: NULL;
	const bool		dual	  = saber && saber->HeldMoves( ).Current( ) == LS_JUMPATTACK_DUAL;
	int				elapsed	  = 0;
	int				remaining = 0;
	if ( gameLocal.isMultiplayer ) {
		// During command replay the displayed pose can be ahead of the move.
		if ( dual ) {
			elapsed	  = gameLocal.time - saber->HeldMoves( ).StartTime( );
			remaining = saber->HeldMoves( ).EndTime( ) - gameLocal.time;
		}
	} else {
		const idAnimBlend &legs = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
		if ( !idStr::Icmp( legs.AnimFullName( ), "BOTH_JUMPATTACK6" ) ) {
			elapsed	  = gameLocal.time - legs.GetStartTime( );
			remaining = legs.GetEndTime( ) - gameLocal.time;
		}
	}
	if ( DualJumpWindow( elapsed, remaining ) ) {
		minimum = dualJumpMins;
		return false;
	}
	if ( minimum != dualJumpMins ) {
		return false;
	}

	// Do not expand an already intersecting hull. Let the native stuck
	// recovery move it clear before retrying.
	if ( gameLocal.Contents( &actor, origin, &hull, hull.GetAxis( ), mask, &actor ) ) {
		return false;
	}
	trace_t down;
	gameLocal.Translation( &actor, down, origin, origin + gravity * minimum, &hull, hull.GetAxis( ), mask, &actor );
	const float lift	   = ( 1.0f - down.fraction ) * minimum;
	float		upFraction = 1.0f;
	if ( lift > 0.0f ) {
		trace_t up;
		gameLocal.Translation( &actor, up, origin, origin - gravity * lift, &hull, hull.GetAxis( ), mask, &actor );
		upFraction = up.fraction;
	}
	switch ( FixMins( down.fraction, upFraction, remaining ) ) {
		case fixMins_t::Retry:
			return false;
		case fixMins_t::Crouch:
			// Shift the feet to the old lower plane while dropping the top
			// by the same amount. The occupied volume stays unchanged.
			origin -= gravity * minimum;
			minimum = 0.0f;
			if ( dual ) {
				saber->InterruptDualJumpAttack( );
			}
			return true;
		case fixMins_t::Lift:
			origin -= gravity * lift;
			break;
		case fixMins_t::Expand:
			break;
	}
	minimum = 0.0f;
	return false;
}
} // namespace jkx
