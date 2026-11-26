#pragma once

#include "../ai/Jedi.h"
#include "../OutcastRandom.h"
#include "SaberBlade.h"

namespace jkx {

// Outcast ForceShootLightning uses the hand as the ray origin and the view as its direction.
inline void ShootNarrowLightning( idActor &caster, const idVec3 &forward ) {
	idVec3				start = caster.GetEyePosition( );
	idMat3				axis;
	const jointHandle_t joint = caster.GetAnimator( )->GetJointHandle( "lhand" );
	if ( joint != INVALID_JOINT ) {
		caster.GetJointWorldTransform( joint, gameLocal.time, start, axis );
	}
	const idVec3 end	= start + forward * 2048.0f;
	idEntity	*ignore = &caster;
	idEntity	*target = NULL;
	for ( int i = 0; i < 10; ++i ) {
		trace_t hit;
		gameLocal.TracePoint( &caster, hit, start, end, MASK_SHOT_RENDERMODEL, ignore );
		if ( hit.fraction <= 0.0f || hit.fraction >= 1.0f ) {
			return;
		}
		target = gameLocal.GetTraceEntity( hit );
		if ( !target ) {
			return;
		}
		// The retail trace continues past a saber NPC when its dodge is declined.
		if ( target->IsType( jkxJedi::Type ) && HasEquippedSaber( *target ) &&
			 !static_cast<jkxJedi *>( target )->DodgeInstantShot( caster, start, end ) ) {
			if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
				gameLocal.Printf( "JEDI_LIGHTNING_PASS t=%d caster=%s target=%s\n", gameLocal.time, caster.GetName( ),
								  target->GetName( ) );
			}
			start  = hit.endpos;
			ignore = target;
			continue;
		}
		break;
	}
	if ( !target || !target->fl.takedamage || target->spawnArgs.GetBool( "force_immune" ) ) {
		return;
	}
	if ( target->IsType( idActor::Type ) && static_cast<idActor *>( target )->team == caster.team ) {
		const bool hostileCaster = caster.IsType( idAI::Type ) && static_cast<idAI &>( caster ).GetEnemy( ) == target;
		const bool hostileTarget =
			target->IsType( idAI::Type ) && static_cast<idAI *>( target )->GetEnemy( ) == &caster;
		if ( !hostileCaster && !hostileTarget ) {
			return;
		}
	}
	int damage = 1 + jk2::RandomInteger( gameLocal.random, 3 );
	if ( target->IsType( jkxJedi::Type ) && static_cast<jkxJedi *>( target )->ResistLightning( ) ) {
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "JEDI_LIGHTNING_RESIST t=%d caster=%s target=%s\n", gameLocal.time, caster.GetName( ),
							  target->GetName( ) );
		}
		return;
	}
	if ( HasEquippedSaber( *target ) ) {
		damage = jk2::RandomInteger( gameLocal.random, 2 ) ? 0 : 1;
	}
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "JEDI_LIGHTNING_HIT t=%d caster=%s target=%s damage=%d\n", gameLocal.time, caster.GetName( ),
						  target->GetName( ), damage );
	}
	if ( damage > 0 ) {
		target->Damage( &caster, &caster, forward, "damage_force_lightning", damage, INVALID_JOINT );
	}
}

} // namespace jkx
