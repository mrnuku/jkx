#include "../../Game_local.h"
#include "../../Weapon.h"
#include "WeaponMelee.h"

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

// Academy wp_melee.cpp. The hit test is independent of the visible hands.
bool jkxWeaponMelee::Melee( idActor &attacker, const idVec3 &muzzle, const idVec3 &direction, bool alternate ) {
	const bool	player = attacker.IsType( idPlayer::Type );
	const float range  = player ? 32.0f : 64.0f;
	trace_t		trace;
	gameLocal.TraceBounds( &attacker, trace, muzzle, muzzle + range * direction, idBounds( vec3_origin ).Expand( 6.0f ),
						   CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_PROJECTILECLIP, &attacker );
	idEntity *hit = trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	if ( !hit || !hit->fl.takedamage ) {
		return false;
	}
	int damage = player ? 3 : 2 * g_skill.GetInteger( ) + 1;
	if ( !attacker.spawnArgs.GetBool( "droid_melee" ) ) {
		damage *= ( player && !alternate ? 1 : 2 ) + gameLocal.random.RandomInt( 2 );
	}
	if ( !player && attacker.spawnArgs.GetBool( "heavy_melee" ) ) {
		damage *= 4;
	}
	hit->Damage( &attacker, &attacker, direction, "academy_melee_damage", float( damage ), INVALID_JOINT );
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
	if ( !owner || wfl.disabled || gameLocal.time < nextAttackTime || owner->GetGameTitle( ) != jkx::GAME_JK3 ||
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
	const char *clip	  = gameLocal.random.RandomInt( 2 ) ? "BOTH_MELEE1" : "BOTH_MELEE2";
	const int	animation = animator->GetAnim( clip );
	if ( !animation ) {
		return SRESULT_WAIT;
	}
	const idMat3 axis	  = owner->viewAngles.ToMat3( );
	const idVec3 muzzle	  = owner->GetEyePosition( ) - axis[ 1 ] * 8.0f;
	const bool	 hit	  = Melee( *owner, muzzle, axis[ 0 ], alternate );
	const bool	 standing = !owner->IsCrouching( ) && owner->GetPhysics( )->HasGroundContacts( ) &&
							owner->GetPhysics( )->GetLinearVelocity( ).LengthSqr( ) < 1.0f;
	owner->spawnArgs.Set( "melee_clip", clip );
	owner->spawnArgs.SetBool( "melee_standing", standing );
	owner->WeaponFireFeedback( &spawnArgs );
	nextAttackTime = gameLocal.time + animator->AnimLength( animation );
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "ACADEMY_MELEE alt=%d clip=%s standing=%d hit=%d duration=%d\n", int( alternate ), clip,
						  int( standing ), int( hit ), nextAttackTime - gameLocal.time );
	}
	return SRESULT_WAIT;
}
