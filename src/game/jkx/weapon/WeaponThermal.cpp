#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponThermal.h"
#include "Weapon.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponThermal )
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

jkxWeapon::fireProfile_t jkxWeaponThermal::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( jk2::weapon_t::WP_THERMAL, altFire );
}

void jkxWeaponThermal::ProcessTrigger( bool altFire ) {
	if ( chargeStart >= 0 ) {
		const bool held = chargeAlternate ? altFire : wsfl.attack;
		if ( !held ) {
			Throw( );
		}
		return;
	}
	if ( ( altFire || wsfl.attack ) && gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= 1 ) {
		chargeStart		= gameLocal.time;
		chargeAlternate = altFire;
		StartSound( "snd_charge", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
}

void jkxWeaponThermal::Throw( ) {
	const int units =
		jkxWeaponFire::Profile( jk2::weapon_t::WP_THERMAL, chargeAlternate, gameLocal.time - chargeStart ).charge;
	const bool altFire = chargeAlternate;
	CancelTrigger( );
	firingUnits = units;
	FireShot( altFire, FireProfile( altFire ) );
	firingUnits = 0;
}

void jkxWeaponThermal::CancelTrigger( ) {
	if ( chargeStart >= 0 ) {
		chargeStart = -1;
		StopSound( SND_CHANNEL_WEAPON, false );
	}
}

void jkxWeaponThermal::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	jkxWeaponFire::FinishProjectile( *projectile, firingUnits );
	const idVec3 velocity = projectile->GetPhysics( )->GetLinearVelocity( );
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_THERMAL_SHOT %d %d %d %d %.2f %.2f\n", gameLocal.time,
						  int( projectile->spawnArgs.GetBool( "thermal_alt" ) ), firingUnits, TotalAmmoCount( ),
						  velocity.Length( ), velocity.z );
	}
}
