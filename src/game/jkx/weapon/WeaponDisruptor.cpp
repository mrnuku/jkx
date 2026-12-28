// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponDisruptor.h"
#include "Weapon.h"
#include "../mp/Player.h"
#include "../sp/weapon/LastCharge.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponDisruptor )
END_CLASS

void jkxWeaponDisruptor::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( weaponChargeTime );
}

void jkxWeaponDisruptor::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( weaponChargeTime );
	weaponChargeTime = idMath::ClampInt( -1, gameLocal.time, weaponChargeTime );
}

jkxWeapon::fireProfile_t jkxWeaponDisruptor::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_DISRUPTOR, altFire );
}

void jkxWeaponDisruptor::ProcessTrigger( bool altFire ) {
	if ( weaponChargeTime >= 0 ) {
		if ( gameLocal.isMultiplayer && !owner->IsZoomed( ) ) {
			CancelTrigger( );
		} else if ( !owner->IsZoomed( ) || !wsfl.attack || !jkxWeaponFire::HoldCharge( *owner, weaponChargeTime ) ) {
			// SP PM_DoChargedWeapons releases the charged shot as soon as
			// zoom ends, even when primary fire is still held.
			DisruptorAltFire( );
		}
		return;
	}
	// In SP the scope button toggles the view independently of firing.
	if ( !wsfl.attack || ( gameLocal.isMultiplayer && altFire ) || gameLocal.time < nextAttackTime ) {
		return;
	}
	if ( owner->IsZoomed( ) ) {
		if ( owner->IsType( jkxMultiplayerPlayer::Type ) &&
			 !static_cast<jkxMultiplayerPlayer *>( owner )->ScopeLocked( ) ) {
			return;
		}
		const int ammo = AmmoAvailable( );
		if ( gameLocal.isMultiplayer ? ammo >= 6 : jkx::CanStartChargeSP( ammo ) ) {
			weaponChargeTime = gameLocal.time;
			StartSound( "snd_charge", SND_CHANNEL_WEAPON, 0, false, NULL );
			if ( !jkxWeaponFire::HoldCharge( *owner, weaponChargeTime ) ) {
				DisruptorAltFire( );
			}
		}
		return;
	}
	const bool logShot = jkx::LogEnabled( d_weapon, 2 );
	const int  before  = logShot ? AmmoAvailable( ) : 0;
	FireShot( false, FireProfile( false ) );
	if ( logShot && AmmoAvailable( ) < before ) {
		gameLocal.Printf( "JKX_DISRUPTOR_SHOT %d 0 1 %d\n", gameLocal.time, TotalAmmoCount( ) );
	}
}

void jkxWeaponDisruptor::DisruptorAltFire( ) {
	const fireProfile_t profile = jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_DISRUPTOR, true,
														  gameLocal.time - weaponChargeTime, AmmoAvailable( ) );
	CancelTrigger( );
	jkxWeaponFire::PrepareHitscan( attackAltDict, jkx::weapon_t::WP_DISRUPTOR, true, profile.charge );
	const bool logShot = jkx::LogEnabled( d_weapon, 2 );
	const int  before  = logShot ? AmmoAvailable( ) : 0;
	FireShot( true, profile, profile.power );
	if ( logShot && AmmoAvailable( ) < before ) {
		gameLocal.Printf( "JKX_DISRUPTOR_SHOT %d 1 %d %d\n", gameLocal.time, profile.charge, TotalAmmoCount( ) );
	}
}

void jkxWeaponDisruptor::CancelTrigger( ) {
	if ( weaponChargeTime >= 0 ) {
		weaponChargeTime = -1;
		StopSound( SND_CHANNEL_WEAPON, false );
	}
}
