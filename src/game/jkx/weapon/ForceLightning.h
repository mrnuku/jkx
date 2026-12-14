#pragma once
#include "../force/Powers.h"

#include "../ai/Jedi.h"
#include "../OutcastRandom.h"
#include "../../Projectile.h"
#include "SaberBlade.h"

namespace jkx {

// Outcast ForceShootLightning uses the hand as the ray origin and the view as its direction.
inline idVec3 LightningHand( idActor &caster ) {
	idVec3				start = caster.GetEyePosition( );
	idMat3				axis;
	const jointHandle_t joint = caster.GetAnimator( )->GetJointHandle( "lhand" );
	if ( joint != INVALID_JOINT ) {
		caster.GetJointWorldTransform( joint, gameLocal.time, start, axis );
	}
	return start;
}

inline void ForceLightningDamage( idActor &caster, idEntity *target, const idVec3 &forward, int coneDamage ) {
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
	int damage = coneDamage;
	if ( damage == 0 ) {
		damage = 1 + jk2::RandomInteger( gameLocal.random, 3 );
	}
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
	if ( damage > 0 && ActiveRank( *target, campaignPower_t::Absorb ) ) {
		const int residual = AbsorbConversion( *target, caster.spawnArgs.GetInt( "force_lightning_level" ), 1 );
		damage			   = residual == 0 ? 0 : damage / ( residual == 1 ? 4 : 2 );
	}
	if ( damage > 0 ) {
		target->Damage( &caster, &caster, forward, "damage_force_lightning", damage, INVALID_JOINT );
	}
	if ( target->IsType( idActor::Type ) ) {
		const int deadline = gameLocal.time + ( target->health <= 0 ? 4000 : 500 );
		target->spawnArgs.SetInt( "shockedUntil", Max( target->spawnArgs.GetInt( "shockedUntil" ), deadline ) );
	}
}

inline void ShootNarrowLightning( idActor &caster, const idVec3 &forward ) {
	idVec3		 start	= LightningHand( caster );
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
			 !static_cast<jkxJedi *>( target )->DodgeEvasion( caster, start, end ) ) {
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
	ForceLightningDamage( caster, target, forward, 0 );
}

inline void ShootWideLightning( idActor &caster, const idVec3 &forward ) {
	const idVec3 center = caster.GetPhysics( )->GetOrigin( ) - caster.GetPhysics( )->GetGravityNormal( ) * 24.0f;
	const idVec3 hand	= LightningHand( caster );
	const float	 radius = 512.0f;
	idEntity	*targets[ MAX_GENTITIES ];
	const int	 count =
		gameLocal.EntitiesTouchingBounds( &caster, idBounds( center ).Expand( radius ), -1, targets, MAX_GENTITIES );
	const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( hand, PVS_ALL_PORTALS_OPEN );
	for ( int i = 0; i < count; ++i ) {
		idEntity *target = targets[ i ];
		if ( target == &caster || !target->fl.takedamage || target->health <= 0 ) {
			continue;
		}
		if ( target->IsType( idProjectile::Type ) && static_cast<idProjectile *>( target )->GetOwner( ) == &caster &&
			 !target->spawnArgs.FindKey( "thermal_alt" ) ) {
			continue;
		}
		const idBounds bounds	   = target->GetPhysics( )->GetAbsBounds( );
		const float	   distance	   = bounds.ShortestDistance( center );
		const idVec3   destination = bounds.GetCenter( );
		idVec3		   direction   = destination - center;
		direction.Normalize( );
		const float dot = direction * forward;
		if ( distance >= radius || dot < 0.5f ) {
			continue;
		}
		const idClipModel *clip	 = target->GetPhysics( )->GetClipModel( );
		const bool		   brush = clip && !clip->IsTraceModel( ) && !clip->IsRenderModel( );
		if ( !brush && !gameLocal.pvs.InCurrentPVS( pvs, destination ) ) {
			continue;
		}
		trace_t hit;
		gameLocal.TracePoint( &caster, hit, hand, destination, MASK_SHOT_BOUNDINGBOX, &caster );
		if ( hit.fraction < 1.0f && gameLocal.GetTraceEntity( hit ) != target ) {
			continue;
		}
		int damage = 1;
		damage += int( distance < 100.0f ) + int( distance < 200.0f );
		damage += int( dot > 0.9f ) + int( dot > 0.7f );
		ForceLightningDamage( caster, target, direction, damage );
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
}

} // namespace jkx
