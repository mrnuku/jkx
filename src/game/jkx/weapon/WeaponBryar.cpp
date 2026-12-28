// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../mp/ai/BotHearing.h"
#include "WeaponBryar.h"
#include "Bryar.h"
#include "WeaponFire.h"
#include "../mp/Charge.h"
#include "../sp/weapon/LastCharge.h"
#include "TriggerPolicy.h"
#include "../mp/Player.h"


CLASS_DECLARATION( rvWeapon, jkxWeaponBryar )
END_CLASS

CLASS_STATES_DECLARATION( jkxWeaponBryar )
STATE( "Raise", jkxWeaponBryar::State_Raise )
STATE( "Lower", jkxWeaponBryar::State_Lower )
STATE( "Idle", jkxWeaponBryar::State_Idle )
END_CLASS_STATES

void jkxWeaponBryar::Spawn( ) {
	lowAmmo = 15;
	SetState( "Raise", 0 );
}

int jkxWeaponBryar::ChargeStart( ) const {
	// Observers only need the charge sprite. Never seed the firing thread
	// from a remote start time or it can release a second shot.
	if ( gameLocal.isMultiplayer && gameLocal.isClient && owner && !owner->IsLocalClient( ) ) {
		return remoteChargeTime;
	}
	return weaponChargeTime;
}

void jkxWeaponBryar::CancelCharge( ) {
	if ( weaponChargeTime >= 0 ) {
		StopSound( SND_CHANNEL_ITEM, false );
		weaponChargeTime = -1;
	}
}

void jkxWeaponBryar::CleanupWeapon( ) {
	remoteChargeTime = -1;
	resumeCharge = false;
	CancelCharge( );
}

void jkxWeaponBryar::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
	savefile->WriteInt( weaponChargeTime );
	savefile->WriteBool( requireAltRelease );
	savefile->WriteBool( shotAnimating );
}

void jkxWeaponBryar::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
	savefile->ReadInt( weaponChargeTime );
	savefile->ReadBool( requireAltRelease );
	savefile->ReadBool( shotAnimating );
	resumeCharge = weaponChargeTime >= 0;
}

void jkxWeaponBryar::FireBryarPistol( bool altFire, int charge, float impactCharge ) {
	// The projectile carries visual charge separately from its stepped damage.
	const bool mp = owner->IsType( jkxMultiplayerPlayer::Type );
	// Raven sends the charge count in generic1 so observers see the stronger
	// shot. Here the server selects a projectile definition carrying that count.
	if ( altFire && !gameLocal.isClient ) {
		const char *base = spawnArgs.GetString( "def_altprojectile" );
		if ( !idStr::Icmp( base, "bryar_player_projectile_alt" ) ) {
			if ( mp ) {
				attackAltDict.Set( "classname", jkx::BryarProjectileMP( charge ) );
			}
			// LaunchProjectiles spawns the prepared dictionary without merging
			// the selected definition again. Mirror its charge on the server.
			attackAltDict.SetInt( "bryar_charge", charge );
		}
	}
	const jkx::weaponFireProfile_t profile =
		jkxWeaponFire::Profile( *owner, jkxWeaponFire::Equipped( *owner ), altFire );
	const int cost = mp ? profile.energyPerShot : profile.energyPerShot * charge;
	if ( !AttackWithAmmoCost( altFire, 1, 0.0f, 0.0f, float( charge ), cost, true, impactCharge ) ) {
		return;
	}
	const int previousDeadline = nextAttackTime;
	nextAttackTime			   = gameLocal.time + profile.fireTime;
	if ( !altFire && previousDeadline > gameLocal.previousTime ) {
		nextAttackTime -= gameLocal.time - previousDeadline;
	}
	PlayAnim( ANIMCHANNEL_ALL, altFire ? "altfire" : "fire", 0 );
	shotAnimating = true;
}

stateResult_t jkxWeaponBryar::State_Raise( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_RISING );
		PlayAnim( ANIMCHANNEL_ALL, "raise", parms.blendFrames );
		// During a weapon change the command deadline owns readiness. Initial
		// equip and other untimed raises still wait for the SDK animation.
		return SRESULT_STAGE( owner->WeaponRaising( ) ? 2 : 1 );
	}
	if ( wsfl.lowerWeapon ) {
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( parms.stage == 2 ? !owner->WeaponRaising( ) : AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

stateResult_t jkxWeaponBryar::State_Lower( const stateParms_t &parms ) {
	// The requested slot can change back to this weapon during the drop.
	if ( owner->WeaponRaising( ) ) {
		SetState( "Raise", parms.blendFrames );
		return SRESULT_DONE;
	}
	if ( parms.stage == 0 ) {
		CancelCharge( );
		shotAnimating = false;
		SetStatus( WP_LOWERING );
		PlayAnim( ANIMCHANNEL_ALL, "putaway", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( parms.stage == 1 ) {
		if ( !owner->WeaponDropping( ) && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
			SetStatus( WP_HOLSTERED );
			return SRESULT_STAGE( 2 );
		}
		return SRESULT_WAIT;
	}
	if ( wsfl.raiseWeapon ) {
		SetState( "Raise", parms.blendFrames );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

stateResult_t jkxWeaponBryar::State_Idle( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_READY );
		PlayCycle( ANIMCHANNEL_ALL, "idle", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	bool altFire = false;
	bool paused	 = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || !owner->GetHeldWeaponInput( altFire, &paused ) ) {
		if ( paused ) {
			return SRESULT_WAIT;
		}
		CancelCharge( );
		resumeCharge	  = false;
		requireAltRelease = altFire;
		return SRESULT_WAIT;
	}
	if ( resumeCharge ) {
		// Loading while the button is up must not fire a charged shot by itself.
		resumeCharge = false;
		if ( !altFire ) {
			CancelCharge( );
		}
	}
	if ( requireAltRelease ) {
		requireAltRelease = altFire;
		return SRESULT_WAIT;
	}
	if ( shotAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		shotAnimating = false;
	}
	const bool			academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const jkx::weapon_t pistol	= jkxWeaponFire::Equipped( *owner );
	// Academy's starting pistol is free. WP_BRYAR_OLD shares the blaster
	// reserve and uses the same charged release rules as Outcast.
	const bool freeShot = academy && pistol == jkx::weapon_t::WP_BLASTER_PISTOL;
	const int  ammo		= freeShot ? -1 : AmmoAvailable( );
	const bool mp		= academy || gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP;
	const bool empty	= mp ? ( !gameLocal.isClient || owner->IsLocalClient( ) ) &&
								   !jkx::WeaponSelectable( pistol, ammo, false, academy )
							 : ammo == 0 && ( altFire || wsfl.attack || weaponChargeTime >= 0 );
	if ( empty && gameLocal.time >= nextAttackTime ) {
		CancelCharge( );
		nextAttackTime = gameLocal.time + 500;
		if ( mp ) {
			jkx::BotSoundEventMP( owner->entityNumber, jkx::botSoundMP_t::Other );
		}
		jkxWeaponFire::OutOfAmmoChange( *owner, pistol );
		return SRESULT_WAIT;
	}
	if ( altFire ) {
		if ( weaponChargeTime < 0 && ammo != 0 && ( !mp || ammo != 1 ) && gameLocal.time >= nextAttackTime ) {
			weaponChargeTime = gameLocal.time;
			if ( mp ) {
				jkx::BotSoundEventMP( owner->entityNumber, jkx::botSoundMP_t::Other );
			}
			StartSound( "snd_charge", SND_CHANNEL_ITEM, 0, false, NULL );
		}
		if ( weaponChargeTime < 0 || ( freeShot ? jkx::FreePistolHeldJK3MP( gameLocal.time - weaponChargeTime )
												: jkxWeaponFire::HoldCharge( *owner, weaponChargeTime ) ) ) {
			return SRESULT_WAIT;
		}
	}
	if ( weaponChargeTime >= 0 ) {
		constexpr int chargeStep = 200;
		constexpr int maxCharge	 = 5;
		const int	  held		 = gameLocal.time - weaponChargeTime;
		const int	  level		 = jkxWeaponFire::Profile( *owner, pistol, true, held ).charge;
		CancelCharge( );
		if ( ammo != 0 ) {
			const int availableCharge =
				mp ? maxCharge
				   : jkx::ChargeLimitSP( ammo, jkxWeaponFire::Profile( *owner, pistol, true ).energyPerShot,
										 maxCharge );
			const float visualCharge	= idMath::ClampFloat( 0.0f, float( availableCharge ) / maxCharge,
															  float( held ) / ( chargeStep * maxCharge ) );
			FireBryarPistol( true, Min( level, availableCharge ), visualCharge );
		}
		return SRESULT_WAIT;
	}
	if ( wsfl.attack && ammo != 0 && gameLocal.time >= nextAttackTime ) {
		FireBryarPistol( false, 1 );
		return SRESULT_WAIT;
	}
	return SRESULT_WAIT;
}
