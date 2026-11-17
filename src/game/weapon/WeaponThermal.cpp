#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"
#include "WeaponThermal.h"
#include "WeaponE11.h"


CLASS_DECLARATION( jkxWeaponE11, jkxWeaponThermal )
END_CLASS

void jkxWeaponThermal::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( chargeStart );
	savefile->WriteBool( chargeAlternate );
}

void jkxWeaponThermal::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( chargeStart );
	savefile->ReadBool( chargeAlternate );
	chargeStart = idMath::ClampInt( -1, gameLocal.time, chargeStart );
}

jkxWeaponE11::fireProfile_t jkxWeaponThermal::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 0.0f, 400, 1 } : fireProfile_t{ 0.0f, 800, 1 };
}

void jkxWeaponThermal::ProcessTrigger( bool alternate ) {
	if ( chargeStart >= 0 ) {
		const bool held = chargeAlternate ? alternate : wsfl.attack;
		if ( !held ) {
			Throw( );
		}
		return;
	}
	if ( ( alternate || wsfl.attack ) && gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= 1 ) {
		chargeStart		= gameLocal.time;
		chargeAlternate = alternate;
		StartSound( "snd_charge", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
}

void jkxWeaponThermal::Throw( ) {
	const int  units	 = idMath::ClampInt( 1, 3, 1 + ( gameLocal.time - chargeStart ) / 150 );
	const bool alternate = chargeAlternate;
	CancelTrigger( );
	firingUnits = units;
	FireShot( alternate, FireProfile( alternate ) );
	firingUnits = 0;
}

void jkxWeaponThermal::CancelTrigger( ) {
	if ( chargeStart >= 0 ) {
		chargeStart = -1;
		StopSound( SND_CHANNEL_WEAPON, false );
	}
}

void jkxWeaponThermal::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeaponE11::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	idVec3 velocity = projectile->GetPhysics( )->GetLinearVelocity( );
	velocity *= float( firingUnits ) / 3.0f;
	velocity.z += 100.0f;
	projectile->GetPhysics( )->SetLinearVelocity( velocity );
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_THERMAL_SHOT %d %d %d %d %.2f %.2f\n", gameLocal.time,
						  int( projectile->spawnArgs.GetBool( "thermal_alt" ) ), firingUnits, TotalAmmoCount( ),
						  velocity.Length( ), velocity.z );
	}
}
