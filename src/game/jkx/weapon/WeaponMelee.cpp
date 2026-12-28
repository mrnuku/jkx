// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Weapon.h"
#include "WeaponMelee.h"
#include "../sp/ai/GalakMech.h"
#include "../ai/ImperialProbe.h"
#include "../ai/Interrogator.h"
#include "../ai/Sentry.h"
#include "../../anim/Anim_Library.h"
#include "../sp/weapon/Melee.h"
#include "../jk3sp/weapon/Kick.h"
#include "../sp/LookEnemy.h"

CLASS_DECLARATION( rvWeapon, jkxWeaponMelee )
END_CLASS

CLASS_STATES_DECLARATION( jkxWeaponMelee )
STATE( "Idle", jkxWeaponMelee::State_Idle )
END_CLASS_STATES

void jkxWeaponMelee::Spawn( ) {
	punchDeadline = 0;
	punchNumber	  = 0;
	SetState( "Idle", 0 );
}

void jkxWeaponMelee::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
}

void jkxWeaponMelee::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
}

bool jkx::DroidMeleeSP( const idActor &actor ) {
	// PM_DroidMelee enumerates five classes. A mechanical rig alone
	// doesn't exempt an actor from the ordinary windup and damage roll.
	const char *kind = actor.spawnArgs.GetString( "npc_class" );
	return !idStr::Icmp( kind, "probe" ) || !idStr::Icmp( kind, "seeker" ) || !idStr::Icmp( kind, "interrogator" ) ||
		   !idStr::Icmp( kind, "sentry" ) || !idStr::Icmp( kind, "remote" ) || actor.IsType( jkxImperialProbe::Type ) ||
		   actor.IsType( jkxSentry::Type ) || actor.IsType( jkxInterrogator::Type );
}

int jkx::PickMeleeAnimSP( idActor &actor, bool alternate, bool droid ) {
	idAnimator &rig = *actor.GetAnimator( );
	if ( actor.GetGameTitle( ) == GAME_JK2 && actor.IsType( idPlayer::Type ) && !droid ) {
		return rig.GetAnim( alternate ? "BOTH_MELEE2" : "BOTH_MELEE1" );
	}
	// Droids pick once. PM_PickAnim retries missing humanoid punches.
	const int first	 = rig.GetAnim( "BOTH_MELEE1" );
	const int second = rig.GetAnim( "BOTH_MELEE2" );
	if ( !first && !second ) {
		return 0;
	}
	int pose = 0;
	for ( int i = 0; i < ( droid ? 1 : 1000 ) && !pose; ++i ) {
		pose = gameLocal.random.RandomInt( 2 ) ? second : first;
	}
	return pose;
}

int jkx::MeleeDurationSP( idActor &actor, int animation ) {
	const idAnim	*anim = actor.GetAnimator( )->GetAnim( animation );
	const idMD5Anim *clip = anim ? anim->MD5Anim( 0 ) : NULL;
	if ( !clip ) {
		return 0;
	}
	const int rate = clip->FrameRate( );
	return rate ? MeleeHoldSP( actor.GetGameTitle( ) == GAME_JK3, clip->NumFrames( ),
							   LibraryFrameMsec( rate < 0 ? -rate : rate ) )
				: 0;
}

// WP_Melee traces from the muzzle independently of the visible hands.
bool jkxWeaponMelee::Melee( idEntity &attacker, const idVec3 &muzzle, const idVec3 &direction, bool alternate ) {
	const bool	   academy = attacker.GetGameTitle( ) == jkx::GAME_JK3;
	const bool	player = attacker.IsType( idPlayer::Type );
	const float	   range   = jkx::MeleeReachSP( player );
	trace_t		trace;
	const idBounds hull = idBounds( vec3_origin ).Expand( 6.0f );
	const int	   mask = MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE;
	gameLocal.TraceBounds( &attacker, trace, muzzle, muzzle, hull, mask, &attacker );
	if ( trace.fraction == 1.0f ) {
		gameLocal.TraceBounds( &attacker, trace, muzzle, muzzle + range * direction, hull, mask, &attacker );
	}
	idEntity *hit = trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	if ( !hit ) {
		return false;
	}
	// OpenJK adds the Academy world impact to Raven's actor contact.
	if ( academy && ( hit == gameLocal.world || hit->fl.takedamage ) ) {
		gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, "effects/jk3/melee/punch_impact", false ),
							  trace.endpos, direction.ToMat3( ) );
	}
	if ( hit == gameLocal.world ) {
		return false;
	}
	const bool droid  = attacker.IsType( idActor::Type ) && jkx::DroidMeleeSP( static_cast<idActor &>( attacker ) );
	const bool heavy  = jkx::HeavyMeleeSP( academy, attacker.IsType( jkxNPC::Type ),
										   !idStr::Icmp( attacker.spawnArgs.GetString( "npc_type" ), "chewie" ) );
	const int  damage = jkx::MeleeDamageSP( player, alternate, droid, heavy, g_skill.GetInteger( ),
											droid ? 0 : gameLocal.random.RandomInt( 2 ) );
	if ( !hit->fl.takedamage ) {
		return false;
	}
	if ( !academy ) {
		const char *cue = va( "jkx/jk2/melee/punch%d", 1 + gameLocal.random.RandomInt( 4 ) );
		hit->StartSoundShader( declManager->FindSound( cue, false ), SND_CHANNEL_ANY, 0, false, NULL );
	}
	if ( hit->IsType( jkxGalakMech::Type ) && !static_cast<jkxGalakMech *>( hit )->ShieldActive( ) ) {
		return true;
	}
	const char *definition = heavy ? "academy_heavy_melee_damage" : "academy_melee_damage";
	hit->Damage( &attacker, &attacker, direction, definition, float( damage ), INVALID_JOINT );
	return true;
}

#include "../jk3mp/WeaponMelee.inl"

stateResult_t jkxWeaponMelee::State_Idle( const stateParms_t &parms ) {
	if ( owner && owner->WeaponRaising( ) ) {
		if ( status != WP_RISING ) {
			SetStatus( WP_RISING );
		}
		return SRESULT_WAIT;
	}
	if ( wsfl.lowerWeapon ) {
		if ( owner->WeaponDropping( ) ) {
			if ( !IsLowering( ) ) {
				SetStatus( WP_LOWERING );
			}
			return SRESULT_WAIT;
		}
		SetStatus( WP_HOLSTERED );
		return SRESULT_WAIT;
	}
	if ( parms.stage == 0 || wsfl.raiseWeapon || status == WP_RISING ) {
		SetStatus( WP_READY );
		return SRESULT_STAGE( 1 );
	}
	bool alternate = false;
	if ( !owner || wfl.disabled || gameLocal.time < nextAttackTime || owner->GetGameTitle( ) == jkx::TITLE_UNSET ||
		 !owner->GetHeldWeaponInput( alternate ) || ( !alternate && !wsfl.attack ) ) {
		return SRESULT_WAIT;
	}
	if ( gameLocal.isMultiplayer ) {
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
			 ( !gameLocal.isClient || owner->IsLocalClient( ) ) ) {
			FireMeleeJK3MP( alternate );
		}
		return SRESULT_WAIT;
	}
	idAnimator *animator  = owner->GetAnimator( );
	if ( owner->GetGameTitle( ) == jkx::GAME_JK3 && alternate && cvarSystem->GetCVarBool( "g_debugMelee" ) ) {
		const bool	grab = ( owner->usercmd.buttons & BUTTON_ATTACK ) != 0;
		const char *pose = "BOTH_KYLE_GRAB";
		jkx::saberMoveName_t kick = jkx::LS_NONE;
		if ( grab ) {
			if ( !owner->GetPhysics( )->HasGroundContacts( ) ) {
				return SRESULT_WAIT;
			}
		} else {
			if ( owner->oldButtons & BUTTON_ZOOM ) {
				return SRESULT_WAIT;
			}
			kick = jkx::SelectKickJK3SP( *owner, jkx::PlayerLookEnemy( *owner ) );
			if ( kick == jkx::LS_NONE ) {
				return SRESULT_WAIT;
			}
			pose = jkx::saberMoveData[ kick ].anim;
		}
		const int clip = animator->GetAnim( pose );
		if ( clip && owner->StartSaberAttackPose( clip, 0, true ) ) {
			nextAttackTime = animator->CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) + ( grab ? 200 : 0 );
			owner->spawnArgs.Set( "meleeSpecial", pose );
			owner->spawnArgs.SetInt( "meleeSpecialUntil", nextAttackTime );
			if ( !grab ) {
				owner->AutoKickViewJK3SP( kick );
			}
			if ( grab ) {
				owner->spawnArgs.SetInt( "jkGrabUntil", nextAttackTime );
			}
		}
		return SRESULT_WAIT;
	}
	const int	animation = jkx::PickMeleeAnimSP( *owner, alternate, false );
	if ( !animation ) {
		return SRESULT_WAIT;
	}
	const idMat3 axis	  = owner->viewAngles.ToMat3( );
	const idVec3 muzzle	  = owner->GetEyePosition( ) - axis[ 1 ] * 8.0f;
	const char	*clip	  = animator->GetAnim( animation )->FullName( );
	// In both campaigns ordinary punches generate EV_FIRE_WEAPON, even
	// when Outcast used the alternate button to pick the second animation.
	const bool hit		= Melee( *owner, muzzle, axis[ 0 ], false );
	const bool standing = owner->usercmd.upmove >= 0 && owner->GetPhysics( )->GetLinearVelocity( ) == vec3_zero;
	owner->spawnArgs.Set( "melee_clip", clip );
	owner->spawnArgs.SetBool( "melee_standing", standing );
	owner->WeaponFireFeedback( &spawnArgs );
	nextAttackTime = gameLocal.time + jkx::MeleeDurationSP( *owner, animation );
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "ACADEMY_MELEE alt=%d clip=%s standing=%d hit=%d duration=%d\n", int( alternate ), clip,
						  int( standing ), int( hit ), nextAttackTime - gameLocal.time );
	}
	return SRESULT_WAIT;
}
