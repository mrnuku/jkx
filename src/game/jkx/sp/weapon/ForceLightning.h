// Copyright (C) 2026 JKX
#pragma once
#include "../../force/Lightning.h"
#include "../force/Counter.h"
#include "../../jk3sp/force/SaberPose.h"
#include "../../jk3sp/Movement.h"
#include "../../weapon/ForcePresentation.h"
#include "../force/ForceTarget.h"
#include "../force/ActorTarget.h"
#include "../../force/Powers.h"

#include "../../ai/Jedi.h"
#include "../ai/GalakMech.h"
#include "../../weapon/WeaponSaber.h"
#include "../../OutcastRandom.h"
#include "../../../Projectile.h"
#include "../../weapon/SaberBlade.h"

namespace jkx {

// Raven's FIXME about a stationary full-body pose was never implemented.
// Both games keep locomotion on the legs, even for the two-handed version.
inline const char *ForceLightningAnim( const idAnimBlend &torso, bool academy, int rank, bool handsFree,
									   bool activation, bool &loop ) {
	loop = false;
	if ( rank < 2 ) {
		return "BOTH_FORCELIGHTNING";
	}
	const bool	twoHanded	 = TwoHandedLightningSP( academy, rank, handsFree );
	const char *start		 = twoHanded ? "BOTH_FORCE_2HANDEDLIGHTNING_START" : "BOTH_FORCELIGHTNING_START";
	const bool	playingStart = !idStr::Icmp( torso.AnimFullName( ), start ) && !torso.IsDone( gameLocal.time );
	loop					 = HoldLightningSP( academy, rank, activation, playingStart );
	if ( !loop ) {
		return start;
	}
	return twoHanded ? "BOTH_FORCE_2HANDEDLIGHTNING_HOLD" : "BOTH_FORCELIGHTNING_HOLD";
}

inline const char *LightningReleaseSP( const char *clip ) {
	if ( !idStr::Icmp( clip, "BOTH_FORCELIGHTNING_START" ) || !idStr::Icmp( clip, "BOTH_FORCELIGHTNING_HOLD" ) ) {
		return "BOTH_FORCELIGHTNING_RELEASE";
	}
	if ( !idStr::Icmp( clip, "BOTH_FORCE_2HANDEDLIGHTNING_START" ) ||
		 !idStr::Icmp( clip, "BOTH_FORCE_2HANDEDLIGHTNING_HOLD" ) ) {
		return "BOTH_FORCE_2HANDEDLIGHTNING_RELEASE";
	}
	return NULL;
}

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

inline bool BlockLightningJK3( idActor &caster, idEntity &target, int &damage ) {
	jkxJedi		   *jedi   = target.IsType( jkxJedi::Type ) ? static_cast<jkxJedi *>( &target ) : NULL;
	rvWeapon	   *weapon = target.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( target ).weapon : NULL;
	jkxWeaponSaber *saber =
		weapon && weapon->IsType( jkxWeaponSaber::Type ) ? static_cast<jkxWeaponSaber *>( weapon ) : NULL;
	if ( !jedi && !saber ) {
		return false;
	}
	// Lightning has its own ready/parry/return gate. In particular it
	// doesn't require an active melee block or a positive defense rank.
	const saberMoveName_t move	= jedi ? jedi->HeldMoves( ).Current( ) : saber->HeldMoves( ).Current( );
	const bool			  ready = move == LS_READY || ( move >= LS_R_TL2BR && move <= LS_R_T2B ) ||
								  ( move >= LS_PARRY_UP && move <= LS_PARRY_LL );
	idAnimator			 &rig	= *target.GetAnimator( );
	const char			 *torso = rig.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	const bool special = ForceSuperBreakJK3( torso ) || SpecialAttackForVariant( torso, gameVariant_t::JK3SP ) ||
						 InSpecialJump( torso ) || SpecialJumpJK3( torso );
	if ( !LightningParrySP( !jedi || jedi->Rank( ) >= jk2::RANK_LT_COMM,
							jedi ? !jedi->SaberInFlight( ) : saber->HeldForLightning( ), ready,
							jk2::InKnockdown( *rig.CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ), special ) ) {
		return false;
	}
	idVec3 eye;
	idMat3 axis;
	static_cast<idActor &>( target ).GetViewPos( eye, axis );
	const idAngles delta =
		( ( caster.GetPhysics( )->GetOrigin( ) - target.GetPhysics( )->GetOrigin( ) ).ToAngles( ) - axis.ToAngles( ) )
			.Normalize180( );
	if ( !LightningInFOV( delta.yaw, delta.pitch ) ) {
		return false;
	}
	const int defense = idMath::ClampInt( 0, 3, target.spawnArgs.GetInt( "saber_defense" ) );
	if ( jk2::RandomInteger( gameLocal.random, defense * 3 + 1 ) ) {
		damage = 0;
	}
	if ( ActiveRank( target, campaignPower_t::Absorb ) < 3 ) {
		if ( jedi ) {
			jedi->PlayBladeReaction( LS_PARRY_UL, false );
		} else {
			saber->PlayBladeReaction( LS_PARRY_UL );
		}
		int debounce;
		if ( jedi ) {
			debounce = jedi->LightningParryDelay( );
		} else {
			static const int parryDebounce[] = { 500, 300, 150, 50 };
			debounce						 = parryDebounce[ defense ];
		}
		target.spawnArgs.SetInt( "saberDefenseDebounce",
								 Max( target.spawnArgs.GetInt( "saberDefenseDebounce" ), gameLocal.time + debounce ) );
		const int	until = gameLocal.time + 100 + jk2::RandomInteger( gameLocal.random, 201 );
		const char *delay = jedi ? "attackDelay" : "force_weapon_until";
		target.spawnArgs.SetInt( delay, Max( target.spawnArgs.GetInt( delay ), until ) );
	}
	return true;
}

inline void ForceLightningDamage( idActor &caster, idEntity *target, const idVec3 &forward, int coneDamage ) {
	if ( !target || !target->fl.takedamage || target->spawnArgs.GetBool( "force_immune" ) ) {
		return;
	}
	if ( target->IsType( idActor::Type ) && static_cast<idActor *>( target )->team == caster.team ) {
		const bool hostileCaster = ForceEnemySP( caster ) == target;
		const bool hostileTarget = ForceEnemySP( *static_cast<idActor *>( target ) ) == &caster;
		if ( !hostileCaster && !hostileTarget ) {
			return;
		}
	}
	int damage = coneDamage;
	if ( damage == 0 ) {
		damage = 1 + jk2::RandomInteger( gameLocal.random, 3 );
	}
	const bool academy = AcademyForce( *target );
	if ( target->IsType( jkxJedi::Type ) && static_cast<jkxJedi *>( target )->ResistLightning( ) ) {
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "JEDI_LIGHTNING_RESIST t=%d caster=%s target=%s\n", gameLocal.time, caster.GetName( ),
							  target->GetName( ) );
		}
		// Outcast bosses resist all damage, but still receive the hit cue and shock.
		damage = academy ? jk2::RandomInteger( gameLocal.random, 2 ) : 0;
	} else if ( HasEquippedSaber( *target ) && !( academy && BlockLightningJK3( caster, *target, damage ) ) ) {
		damage = jk2::RandomInteger( gameLocal.random, 2 ) ? 0 : 1;
	}
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "JEDI_LIGHTNING_HIT t=%d caster=%s target=%s damage=%d\n", gameLocal.time, caster.GetName( ),
						  target->GetName( ), damage );
	}
	if ( academy && target->IsType( jkxGalakMech::Type ) && static_cast<jkxGalakMech *>( target )->ShieldActive( ) ) {
		damage = 0;
	}
	if ( academy && ActiveRank( *target, campaignPower_t::Absorb ) ) {
		const int residual = AbsorbConversion( *target, caster.spawnArgs.GetInt( "force_lightning_level" ), 1 );
		damage			   = LightningAbsorbedSP( damage, residual );
	}
	if ( damage > 0 ) {
		target->Damage( &caster, &caster, forward, "damage_force_lightning", damage, INVALID_JOINT );
	}
	if ( target->IsType( idActor::Type ) ) {
		if ( !jk2::RandomInteger( gameLocal.random, 3 ) ) {
			PlayForceCue( *target, va( "snd_lightninghit%d", 1 + jk2::RandomInteger( gameLocal.random, 3 ) ) );
		}
		// Only the original mechanical classes use the long shock while alive.
		// Academy's saber and assassin droids are immune to Grip, not on this list.
		const bool droid	= target->IsType( jkxGroundDroid::Type ) || target->IsType( jkxSentry::Type ) ||
							  target->IsType( jkxInterrogator::Type ) || target->IsType( jkxImperialProbe::Type ) ||
							  LongShockClassSP( *target );
		const int  deadline = gameLocal.time + LightningShockTimeSP( target->health <= 0, droid );
		target->spawnArgs.SetInt( "shockedUntil", Max( target->spawnArgs.GetInt( "shockedUntil" ), deadline ) );
	}
}

inline idEntity *TraceForceRaySP( idActor &caster, const idVec3 &forward, bool drain ) {
	idVec3		 start	= LightningHand( caster );
	const idVec3 end	= start + forward * ( drain ? 512.0f : 2048.0f );
	idEntity	*ignore = &caster;
	idEntity	*target = NULL;
	for ( int i = 0; i < 10; ++i ) {
		trace_t hit;
		gameLocal.TracePoint( &caster, hit, start, end, MASK_SHOT_RENDERMODEL, ignore );
		if ( hit.fraction <= 0.0f || hit.fraction >= 1.0f ) {
			return NULL;
		}
		target = gameLocal.GetTraceEntity( hit );
		if ( !target ) {
			return NULL;
		}
		// A declined dodge passes the ray through the NPC. Outcast checks
		// the saber, Academy checks Levitation and only rolls on some Drain hits.
		if ( target->IsType( jkxJedi::Type ) &&
			 DodgeLightningSP( AcademyForce( caster ), HasEquippedSaber( *target ),
							   target->spawnArgs.GetInt( "force_jump_level" ) ) &&
			 ( !drain || gameLocal.random.RandomInt( 3 ) == 0 ) &&
			 !static_cast<jkxJedi *>( target )->DodgeEvasion( caster, start, end ) ) {
			if ( !drain && cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
				gameLocal.Printf( "JEDI_LIGHTNING_PASS t=%d caster=%s target=%s\n", gameLocal.time, caster.GetName( ),
								  target->GetName( ) );
			}
			start  = hit.endpos;
			ignore = target;
			continue;
		}
		break;
	}
	return target;
}

inline void ShootNarrowLightning( idActor &caster, const idVec3 &forward ) {
	idEntity *target = TraceForceRaySP( caster, forward, false );
	if ( target ) {
		ForceLightningDamage( caster, target, forward, 0 );
	}
}

inline bool LightningPoseTwoHandedSP( idActor &caster ) {
	const char *clip = caster.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	return AcademyForce( caster ) && ( !idStr::Icmp( clip, "BOTH_FORCE_2HANDEDLIGHTNING" ) ||
									   !idStr::Icmp( clip, "BOTH_FORCE_2HANDEDLIGHTNING_START" ) ||
									   !idStr::Icmp( clip, "BOTH_FORCE_2HANDEDLIGHTNING_HOLD" ) ||
									   !idStr::Icmp( clip, "BOTH_FORCE_2HANDEDLIGHTNING_RELEASE" ) );
}

inline void ShootWideLightning( idActor &caster, const idVec3 &forward, bool twoHanded ) {
	const bool	 cultist = AcademyForce( caster ) && ForceClass( caster, "reborn" ) &&
						   jkxWeaponFire::Equipped( caster ) == weapon_t::WP_NONE;
	const idVec3 center	 = caster.GetPhysics( )->GetOrigin( ) - caster.GetPhysics( )->GetGravityNormal( ) * 24.0f;
	const idVec3 hand	 = LightningHand( caster );
	idEntity	*targets[ MAX_GENTITIES ];
	const int	 count = gameLocal.EntitiesTouchingBounds( &caster, idBounds( center ).Expand( lightningRadiusSP ), -1,
														   targets, MAX_GENTITIES );
	const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( hand );
	for ( int i = 0; i < count; ++i ) {
		idEntity *target = targets[ i ];
		if ( target == &caster || !target->fl.takedamage || target->health <= 0 ) {
			continue;
		}
		if ( target->IsType( idProjectile::Type ) ) {
			const bool owned = static_cast<idProjectile *>( target )->GetOwner( ) == &caster;
			if ( !LightningProjectileTarget( owned, owned && target->spawnArgs.FindKey( "thermal_alt" ) ) ) {
				continue;
			}
		}
		const idBounds bounds	   = target->GetPhysics( )->GetAbsBounds( );
		const float	   distance	   = bounds.ShortestDistance( center );
		const idVec3   destination = bounds.GetCenter( );
		idVec3		   direction   = destination - center;
		direction.Normalize( );
		const float dot = direction * forward;
		if ( !LightningTarget( distance, dot, lightningRadiusSP ) ) {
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
		const int damage = LightningConeDamageSP( distance, dot, cultist, twoHanded );
		ForceLightningDamage( caster, target, direction, damage );
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
}

} // namespace jkx
