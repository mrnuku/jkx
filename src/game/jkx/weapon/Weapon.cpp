// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../mp/ai/BotHearing.h"
#include "Weapon.h"
#include "WeaponPose.h"
#include "DeployedCharge.h"
#include "../mp/Charge.h"

CLASS_DECLARATION( rvWeapon, jkxWeapon )
END_CLASS

CLASS_STATES_DECLARATION( jkxWeapon )
STATE( "Raise", jkxWeapon::State_Raise )
STATE( "Lower", jkxWeapon::State_Lower )
STATE( "Idle", jkxWeapon::State_Idle )
END_CLASS_STATES

void jkxWeapon::Spawn( ) {
	SetState( "Raise", 0 );
}

int jkxWeapon::PresentedChargeStart( ) const {
	// CG_AddPlayerWeapon reads the remote entity's charging state. Feeding
	// that start into the local trigger would release another projectile.
	if ( gameLocal.isMultiplayer && gameLocal.isClient && owner && !owner->IsLocalClient( ) ) {
		return remoteChargeTime;
	}
	return weaponChargeTime;
}

void jkxWeapon::CleanupWeapon( ) {
	remoteChargeTime = -1;
	CancelTrigger( );
}

void jkxWeapon::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
	savefile->WriteBool( shotAnimating );
}

void jkxWeapon::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
	savefile->ReadBool( shotAnimating );
}

void jkxWeapon::PlayShot( bool altFire ) {
	PlayAnim( ANIMCHANNEL_ALL, altFire ? "altfire" : "fire", 0 );
	shotAnimating = true;
	shotDeadline  = nextAttackTime;
}

void jkxWeapon::ReceiveShot( int deadline, bool alternate ) {
	if ( deadline > remoteDeadline ) {
		remoteDeadline = deadline;
		pendingShot	   = true;
		alternateShot  = alternate;
	}
}

void jkxWeapon::PresentRemoteShot( bool altFire ) {
	FireShot( altFire, FireProfile( altFire ) );
}

void jkxWeapon::FireShot( bool altFire, const fireProfile_t &profile, float power ) {
	if ( !AttackWithAmmoCost( altFire, profile.numProjectiles, profile.spread, 0.0f, power, profile.energyPerShot,
							  true ) ) {
		return;
	}
	alternateShot  = altFire;
	nextAttackTime = gameLocal.time + profile.fireTime;
	PlayShot( altFire );
	if ( gameLocal.isMultiplayer && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_FIRE_POSE slot=%d frame=%d weapon=%d alt=%d replay=%d\n", owner->entityNumber,
						  gameLocal.framenum, owner->GetCurrentWeapon( ), altFire, !gameLocal.isNewFrame );
	}
	if ( !gameLocal.isMultiplayer && AmmoAvailable( ) == 0 ) {
		const jkx::weapon_t fired = jkxWeaponFire::FromClass( GetClassname( ) );
		if ( fired == jkx::weapon_t::WP_THERMAL || fired == jkx::weapon_t::WP_TRIP_MINE ) {
			jkxWeaponFire::OutOfAmmoChange( *owner, fired );
			nextAttackTime = gameLocal.time + 50;
		}
	}
}

stateResult_t jkxWeapon::State_Raise( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_RISING );
		PlayAnim( ANIMCHANNEL_ALL, "raise", parms.blendFrames );
		return SRESULT_STAGE( jkx::WeaponRaiseStage( owner->WeaponRaising( ) ) );
	}
	const jkx::weaponPoseStep_t step = jkx::WeaponRaiseStep( parms.stage, wsfl.lowerWeapon );
	if ( step == jkx::weaponPoseStep_t::Lower ) {
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( step == jkx::weaponPoseStep_t::CheckCommand ? !owner->WeaponRaising( ) : AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

stateResult_t jkxWeapon::State_Lower( const stateParms_t &parms ) {
	const jkx::weaponPoseStep_t step =
		jkx::WeaponLowerStep( parms.stage, owner->WeaponRaising( ), owner->WeaponDropping( ), wsfl.raiseWeapon );
	if ( step == jkx::weaponPoseStep_t::Raise ) {
		SetState( "Raise", parms.blendFrames );
		return SRESULT_DONE;
	}
	if ( step == jkx::weaponPoseStep_t::PutAway ) {
		shotAnimating = false;
		SetStatus( WP_LOWERING );
		PlayAnim( ANIMCHANNEL_ALL, "putaway", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( step == jkx::weaponPoseStep_t::CheckAnimation && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		SetStatus( WP_HOLSTERED );
		return SRESULT_STAGE( 2 );
	}
	return SRESULT_WAIT;
}

stateResult_t jkxWeapon::State_Idle( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_READY );
		PlayCycle( ANIMCHANNEL_ALL, "idle", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		CancelTrigger( );
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( shotAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		shotAnimating = false;
	}
	bool altFire = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || owner->health <= 0 || !owner->CanFire( ) ||
		 owner->GuiActive( ) ) {
		CancelTrigger( );
		return SRESULT_WAIT;
	}
	// Remote usercmds can arrive on either side of the snapshot that
	// installs the cooldown. Only the authoritative release owns this pose.
	if ( gameLocal.isMultiplayer && gameLocal.isClient && !owner->IsLocalClient( ) &&
		 ReplicatesShot( owner->GetCurrentWeapon( ) ) ) {
		if ( pendingShot && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_REMOTE_CUE slot=%d weapon=%d time=%d deadline=%d alt=%d\n", owner->entityNumber,
							  owner->GetCurrentWeapon( ), gameLocal.time, remoteDeadline, alternateShot );
		}
		// ReadFromSnapshot already checked freshness against the server clock.
		// A predicted frame can be ahead by the entire cooldown.
		if ( pendingShot ) {
			PresentRemoteShot( alternateShot );
			nextAttackTime = remoteDeadline;
		}
		pendingShot = false;
		return SRESULT_WAIT;
	}
	// PM_Weapon returns before polling the charge buttons during a roll,
	// knockdown or close drain. The previous charge remains armed.
	bool paused = false;
	if ( !owner->GetHeldWeaponInput( altFire, &paused ) ) {
		if ( !paused ) {
			CancelTrigger( );
		}
		return SRESULT_WAIT;
	}
	// PM_Weapon checks both costs even with the triggers released.
	if ( gameLocal.isMultiplayer && gameLocal.time >= nextAttackTime &&
		 owner->GetCurrentWeapon( ) == owner->GetIdealWeapon( ) &&
		 ( !gameLocal.isClient || owner->IsLocalClient( ) ) ) {
		const jkx::weapon_t type	= jkxWeaponFire::FromClass( GetClassname( ) );
		const bool			planted = type == jkx::weapon_t::WP_DET_PACK &&
									  jkxDeployedCharge::HasDetPacks( owner, spawnArgs.GetString( "classname" ) );
		// Once a trigger requests a shot, PM_Weapon tests that mode's cost.
		// Zoom itself only toggles the disruptor scope.
		const bool scoped	 = type == jkx::weapon_t::WP_DISRUPTOR;
		const bool requested = weaponChargeTime < 0 && ( scoped ? wsfl.attack && !altFire : wsfl.attack || altFire );
		const int  ammo		 = AmmoAvailable( );
		const bool academy	 = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
		// Academy PM_Weapon checks movement after PmoveSingle has cleared
		// disallowed jumps. A moving scoped player cannot start a charge.
		if ( scoped && jkx::DisruptorBlockedMP( owner->GetGameTitle( ) == jkx::GAME_JK3, owner->IsZoomed( ),
												owner->usercmd.forwardmove || owner->usercmd.rightmove,
												owner->usercmd.upmove ) ) {
			return SRESULT_WAIT;
		}
		const bool dry =
			requested && ammo >= 0 && ammo < jkx::ShotCost( type, scoped ? owner->IsZoomed( ) : altFire, academy );
		if ( !jkx::WeaponSelectable( type, ammo, planted, academy ) || ( dry && !planted ) ) {
			if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
				gameLocal.Printf( "JKX_NOAMMO slot=%d weapon=%d ammo=%d requested=%d alt=%d frame=%d\n",
								  owner->entityNumber, owner->GetCurrentWeapon( ), ammo, requested, altFire,
								  gameLocal.framenum );
			}
			CancelTrigger( );
			jkx::BotSoundEventMP( owner->entityNumber, jkx::botSoundMP_t::Other );
			jkxWeaponFire::OutOfAmmoChange( *owner, type );
			nextAttackTime = gameLocal.time + 500;
			return SRESULT_WAIT;
		}
	}
	const bool wasCharging = weaponChargeTime >= 0;
	ProcessTrigger( altFire );
	// PM_Weapon records the start once, independent of looping audio.
	if ( gameLocal.isMultiplayer && !wasCharging && weaponChargeTime >= 0 ) {
		jkx::BotSoundEventMP( owner->entityNumber, jkx::botSoundMP_t::Other );
	}
	return SRESULT_WAIT;
}

void jkxWeapon::ProcessTrigger( bool altFire ) {
	if ( gameLocal.time < nextAttackTime || ( !altFire && !wsfl.attack ) ) {
		return;
	}
	// Alternate fire owns the frame even when it is unaffordable.
	const fireProfile_t profile = FireProfile( altFire );
	const int			ammo	= AmmoAvailable( );
	if ( ammo < 0 || ammo >= profile.energyPerShot ) {
		FireShot( altFire, profile );
	}
}

jkxWeapon::fireProfile_t jkxWeapon::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( *owner, jkxWeaponFire::FromClass( GetClassname( ) ), altFire );
}
