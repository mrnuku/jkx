#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponRocket.h"
#include "../jk2mp/Charge.h"
#include "Weapon.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponRocket )
END_CLASS

jkxWeapon::fireProfile_t jkxWeaponRocket::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( jkx::weapon_t::WP_ROCKET_LAUNCHER, altFire );
}

void jkxWeaponRocket::Save( idSaveGame *savefile ) const {
	lockTarget.Save( savefile );
	savefile->WriteInt( lockMsec );
	savefile->WriteInt( lockSeenTime );
}

void jkxWeaponRocket::Restore( idRestoreGame *savefile ) {
	lockTarget.Restore( savefile );
	savefile->ReadInt( lockMsec );
	savefile->ReadInt( lockSeenTime );
	lockMsec = idMath::ClampInt( 0, LOCK_FULL_MSEC, lockMsec );
}

bool jkxWeaponRocket::IsLockCandidate( const idEntity *target ) const {
	if ( target == NULL || target == owner || target->health <= 0 || target->fl.notarget || target->IsHidden( ) ||
		 !target->IsType( idActor::GetClassType( ) ) ) {
		return false;
	}
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ) {
		return target->IsType( idPlayer::Type ) && !static_cast<const idPlayer *>( target )->spectating &&
			   target->GetInstance( ) == owner->GetInstance( ) &&
			   ( !gameLocal.IsTeamGame( ) || static_cast<const idActor *>( target )->team != owner->team );
	}
	return static_cast<const idActor *>( target )->team != owner->team;
}

void jkxWeaponRocket::ClearLock( ) {
	lockTarget	 = NULL;
	lockMsec	 = 0;
	lockSeenTime = 0;
}

void jkxWeaponRocket::UpdateLock( ) {
	bool altFire = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || !IsReady( ) || !owner->GetHeldWeaponInput( altFire ) ) {
		ClearLock( );
		return;
	}
	const idVec3 start = owner->GetEyePosition( );
	const idVec3 end   = start + owner->viewAngles.ToForward( ) * 8192.0f;
	trace_t		 hit;
	gameLocal.TracePoint( owner, hit, start, end, MASK_SHOT_BOUNDINGBOX, owner );
	idEntity *target = hit.fraction < 1.0f && hit.c.entityNum >= 0 && hit.c.entityNum < ENTITYNUM_WORLD
						   ? gameLocal.entities[ hit.c.entityNum ]
						   : NULL;
	if ( !IsLockCandidate( target ) ) {
		const int grace = lockMsec == LOCK_FULL_MSEC ? 1000 : 500;
		if ( !IsLockCandidate( lockTarget.GetEntity( ) ) || gameLocal.time - lockSeenTime > grace ) {
			ClearLock( );
		}
		return;
	}
	if ( lockTarget.GetEntity( ) != target ) {
		ClearLock( );
		lockTarget = target;
	} else {
		const int previous = lockMsec;
		lockMsec		   = Min( LOCK_FULL_MSEC, lockMsec + gameLocal.msec );
		if ( previous < LOCK_FULL_MSEC && lockMsec == LOCK_FULL_MSEC ) {
			StartSound( "snd_lock", SND_CHANNEL_ITEM, 0, false, NULL );
		}
	}
	lockSeenTime = gameLocal.time;
}

void jkxWeaponRocket::UpdateRocketLockMP( ) {
	const int	 now   = gameLocal.time;
	const idVec3 start = owner->GetEyePosition( );
	const idVec3 end   = start + owner->viewAngles.ToForward( ) * 2048.0f;
	trace_t		 hit;
	gameLocal.TracePoint( owner, hit, start, end, MASK_SHOT_BOUNDINGBOX, owner );
	idEntity *target = hit.fraction < 1.0f && hit.c.entityNum >= 0 && hit.c.entityNum < MAX_CLIENTS
						   ? gameLocal.entities[ hit.c.entityNum ]
						   : NULL;
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) && ( gameLocal.framenum % 20 == 0 ) ) {
		gameLocal.Printf( "JKX_ROCKET_AIM slot=%d hit=%d eligible=%d start=(%s) end=(%s)\n", owner->entityNumber,
						  hit.c.entityNum, IsLockCandidate( target ), start.ToString( ), hit.endpos.ToString( ) );
	}
	if ( !IsLockCandidate( target ) ) {
		target = NULL;
	}
	if ( !IsLockCandidate( lockTarget.GetEntity( ) ) || !jkx::rocketLock_t::Retain( now, lockSeenTime ) ) {
		ClearLock( );
	}
	if ( !lockTarget.GetEntity( ) && target ) {
		lockTarget	   = target;
		rocketLockTime = now;
	}
	if ( !target || target != lockTarget.GetEntity( ) ) {
		return;
	}
	lockSeenTime	   = now;
	const int previous = lockMsec;
	lockMsec		   = now - rocketLockTime;
	if ( previous < jkx::rocketLock_t::feedback && lockMsec >= jkx::rocketLock_t::feedback ) {
		if ( owner->IsLocalClient( ) ) {
			StartSound( "snd_lock", SND_CHANNEL_ITEM, 0, false, NULL );
		}
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_ROCKET_LOCK slot=%d target=%d elapsed=%d\n", owner->entityNumber,
							  target->entityNumber, lockMsec );
		}
	}
}

void jkxWeaponRocket::CancelTrigger( ) {
	if ( weaponChargeTime >= 0 ) {
		weaponChargeTime = -1;
		ClearLock( );
	}
}

void jkxWeaponRocket::ReceiveShot( int deadline, bool alternate ) {
	if ( deadline > remoteDeadline ) {
		remoteDeadline = deadline;
		pendingShot	   = true;
		alternateShot  = alternate;
	}
}

void jkxWeaponRocket::ProcessTrigger( bool altFire ) {
	// Remote usercmds can arrive on either side of the snapshot that
	// installs the cooldown. Only the authoritative release owns this pose.
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP && gameLocal.isClient && !owner->IsLocalClient( ) ) {
		if ( pendingShot && gameLocal.time < remoteDeadline ) {
			FireShot( alternateShot, FireProfile( alternateShot ) );
			nextAttackTime = remoteDeadline;
		}
		pendingShot = false;
		return;
	}
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK2MP || ( !altFire && weaponChargeTime < 0 ) ) {
		jkxWeapon::ProcessTrigger( altFire );
		return;
	}
	const fireProfile_t profile = FireProfile( true );
	if ( gameLocal.time < nextAttackTime || ( AmmoAvailable( ) >= 0 && AmmoAvailable( ) < profile.energyPerShot ) ) {
		CancelTrigger( );
		return;
	}
	if ( altFire ) {
		if ( weaponChargeTime < 0 ) {
			weaponChargeTime = gameLocal.time;
		}
		UpdateRocketLockMP( );
		return;
	}
	// Keep the acquired target alive through the synchronous server launch.
	FireShot( true, profile );
	CancelTrigger( );
}

void jkxWeaponRocket::Think( ) {
	if ( gameLocal.isNewFrame && gameLocal.GameVariant( ) != jkx::gameVariant_t::JK2MP ) {
		UpdateLock( );
	}
	jkxWeapon::Think( );
}

void jkxWeaponRocket::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	const bool altFire	 = projectile->IsType( idGuidedProjectile::GetClassType( ) );
	alternateShot		 = altFire;
	idEntity  *target	 = lockTarget.GetEntity( );
	bool	   guided	 = false;
	if ( altFire && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ) {
		const int elapsed = target ? gameLocal.time - rocketLockTime : 0;
		guided			  = IsLockCandidate( target ) && elapsed >= jkx::rocketLock_t::guidance;
		if ( guided ) {
			static_cast<idGuidedProjectile *>( projectile )->GuideTo( target );
		}
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_ROCKET_RELEASE slot=%d target=%d elapsed=%d guided=%d\n", owner->entityNumber,
							  target ? target->entityNumber : -1, elapsed, guided );
		}
	} else if ( altFire && IsLockCandidate( target ) ) {
		// Retail code/game/g_weapon.cpp: eight 150 ms wedges, with a
		// partial-lock chance and a guaranteed fully acquired target.
		guided = jkxWeaponFire::GuideRocket( *projectile, target, lockMsec );
	}
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_ROCKET_SHOT %d %d %d %.2f %d %s\n", gameLocal.time, int( altFire ), TotalAmmoCount( ),
						  projectile->GetPhysics( )->GetLinearVelocity( ).Length( ), lockMsec,
						  guided ? target->GetName( ) : "-" );
	}
}
