#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"
#include "WeaponRocket.h"
#include "WeaponE11.h"


CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXRocket )
END_CLASS

rvWeaponJKXE11::fireProfile_t rvWeaponJKXRocket::FireProfile( bool alternate ) const {
	// Retail ext_data/weapons.dat, WP_ROCKET_LAUNCHER.
	return alternate ? fireProfile_t{ 0.0f, 1000, 1 } : fireProfile_t{ 0.0f, 600, 1 };
}

void rvWeaponJKXRocket::Save( idSaveGame *savefile ) const {
	lockTarget.Save( savefile );
	savefile->WriteInt( lockMsec );
	savefile->WriteInt( lockSeenTime );
}

void rvWeaponJKXRocket::Restore( idRestoreGame *savefile ) {
	lockTarget.Restore( savefile );
	savefile->ReadInt( lockMsec );
	savefile->ReadInt( lockSeenTime );
	lockMsec = idMath::ClampInt( 0, LOCK_FULL_MSEC, lockMsec );
}

bool rvWeaponJKXRocket::IsLockCandidate( const idEntity *target ) const {
	if ( target == NULL || target == owner || target->health <= 0 || target->fl.notarget || target->IsHidden( ) ||
		 !target->IsType( idActor::GetClassType( ) ) ) {
		return false;
	}
	return static_cast<const idActor *>( target )->team != owner->team;
}

void rvWeaponJKXRocket::ClearLock( ) {
	lockTarget	 = NULL;
	lockMsec	 = 0;
	lockSeenTime = 0;
}

void rvWeaponJKXRocket::UpdateLock( ) {
	bool alternate = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || !IsReady( ) || !owner->GetJKXHeldWeaponInput( alternate ) ) {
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

void rvWeaponJKXRocket::Think( ) {
	if ( gameLocal.isNewFrame ) {
		UpdateLock( );
	}
	rvWeaponJKXE11::Think( );
}

void rvWeaponJKXRocket::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	const bool alternate = projectile->IsType( idGuidedProjectile::GetClassType( ) );
	idEntity  *target	 = lockTarget.GetEntity( );
	bool	   guided	 = false;
	if ( alternate && IsLockCandidate( target ) ) {
		// Retail code/game/g_weapon.cpp: eight 150 ms wedges, with a
		// partial-lock chance and a guaranteed fully acquired target.
		const int wedges = lockMsec / LOCK_WEDGE_MSEC;
		guided			 = wedges == 8 || gameLocal.random.RandomFloat( ) * float( wedges ) > 2.0f ||
						   gameLocal.random.RandomFloat( ) > 0.97f;
		if ( guided ) {
			static_cast<idGuidedProjectile *>( projectile )->GuideTo( target );
		}
	}
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_ROCKET_SHOT %d %d %d %.2f %d %s\n", gameLocal.time, int( alternate ), TotalAmmoCount( ),
						  projectile->GetPhysics( )->GetLinearVelocity( ).Length( ), lockMsec,
						  guided ? target->GetName( ) : "-" );
	}
}
