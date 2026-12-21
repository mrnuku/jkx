#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponThermal.h"
#include "TriggerPolicy.h"
#include "../mp/Charge.h"
#include "Weapon.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponThermal )
END_CLASS

void jkxWeaponThermal::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( weaponChargeTime );
	savefile->WriteBool( chargeAlternate );
}

void jkxWeaponThermal::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( weaponChargeTime );
	savefile->ReadBool( chargeAlternate );
	weaponChargeTime = idMath::ClampInt( -1, gameLocal.time, weaponChargeTime );
}

jkxWeapon::fireProfile_t jkxWeaponThermal::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_THERMAL, altFire );
}

void jkxWeaponThermal::ProcessTrigger( bool altFire ) {
	const bool expired				 = weaponChargeTime >= 0 && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP &&
									   jkx::thermalRule_t::Release( gameLocal.time - weaponChargeTime );
	const jkx::chargeButton_t button = jkx::ThermalButton( wsfl.attack, altFire, expired, chargeAlternate );
	const bool				  alternate = button == jkx::chargeButton_t::ALT_FIRE;
	if ( weaponChargeTime >= 0 ) {
		if ( button == jkx::chargeButton_t::NONE ) {
			FireThermalDetonator( );
			return;
		}
		if ( alternate == chargeAlternate ) {
			return;
		}
		CancelTrigger( );
	}
	if ( button != jkx::chargeButton_t::NONE && gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= 1 ) {
		weaponChargeTime = gameLocal.time;
		chargeAlternate	 = alternate;
		StartSound( "snd_charge", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
}

void jkxWeaponThermal::FireThermalDetonator( ) {
	throwTime		   = gameLocal.time - weaponChargeTime;
	const bool altFire = chargeAlternate;
	CancelTrigger( );
	FireShot( altFire, FireProfile( altFire ) );
	throwTime = 0;
}

void jkxWeaponThermal::CancelTrigger( ) {
	if ( weaponChargeTime >= 0 ) {
		weaponChargeTime = -1;
		StopSound( SND_CHANNEL_WEAPON, false );
	}
}

void jkxWeaponThermal::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	jkxWeaponFire::FinishProjectile( *projectile, jkx::weapon_t::WP_THERMAL, throwTime );
	const idVec3 velocity = projectile->GetPhysics( )->GetLinearVelocity( );
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_THERMAL_SHOT %d %d %d %d %.2f %.2f\n", gameLocal.time,
						  int( projectile->spawnArgs.GetBool( "thermal_alt" ) ), throwTime, TotalAmmoCount( ),
						  velocity.Length( ), velocity.z );
	}
}
