// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Weapon.h"
#include "WeaponBaton.h"
#include "WeaponPose.h"
#include "../ai/AlertEvents.h"
#include "WeaponFire.h"


CLASS_DECLARATION( rvWeapon, jkxWeaponBaton )
END_CLASS

CLASS_STATES_DECLARATION( jkxWeaponBaton )
STATE( "Raise", jkxWeaponBaton::State_Raise )
STATE( "Lower", jkxWeaponBaton::State_Lower )
STATE( "Idle", jkxWeaponBaton::State_Idle )
END_CLASS_STATES

void jkxWeaponBaton::Spawn( ) {
	SetState( "Raise", 0 );
}

void jkxWeaponBaton::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
	savefile->WriteBool( shotAnimating );
}

void jkxWeaponBaton::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
	savefile->ReadBool( shotAnimating );
}

void jkxWeaponBaton::Strike( ) {
	// Both historical JK2 fire modes use the same short, ammo-free strike.
	idVec3				start = owner->GetEyePosition( );
	idMat3				muzzleAxis;
	const jointHandle_t joint = viewAnimator->GetJointHandle( "tag_flash" );
	if ( joint != INVALID_JOINT ) {
		GetGlobalJointTransform( true, joint, start, muzzleAxis );
	}
	const idVec3 direction = owner->viewAngles.ToForward( );
	if ( !gameLocal.isClient ) {
		jkxWeaponFire::FireStunBaton( *owner, start, direction );
	}
	owner->WeaponFireFeedback( &spawnArgs );
	jkx::AddAlertEvent( *owner, start, 256.0f, jkx::alertLevel_t::DISCOVERED, jkx::alertType_t::SOUND );
	jkx::AddAlertEvent( *owner, start, 512.0f, jkx::alertLevel_t::DISCOVERED, jkx::alertType_t::SIGHT, false, 20.0f );
	nextAttackTime = gameLocal.time + jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_STUN_BATON, false ).fireTime;
	weaponPresentation.Fired( *owner, spawnArgs, false, start, owner->viewAngles.ToMat3( ),
							  pm_thirdPerson.GetBool( ) ? 0 : owner->entityNumber + 1 );
	PlayAnim( ANIMCHANNEL_ALL, "fire", 0 );
	shotAnimating = true;
}

stateResult_t jkxWeaponBaton::State_Raise( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_RISING );
		viewModel->StartSoundShader( declManager->FindSound( owner->GetGameTitle( ) == jkx::GAME_JK3
																 ? "sound/jk3/weapons/baton/idle.wav"
																 : "sound/jk2/weapons/baton/idle.wav" ),
									 SND_CHANNEL_BODY3, SSF_LOOPING, false, NULL );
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

stateResult_t jkxWeaponBaton::State_Lower( const stateParms_t &parms ) {
	const jkx::weaponPoseStep_t step =
		jkx::WeaponLowerStep( parms.stage, owner->WeaponRaising( ), owner->WeaponDropping( ), wsfl.raiseWeapon );
	if ( step == jkx::weaponPoseStep_t::Raise ) {
		SetState( "Raise", parms.blendFrames );
		return SRESULT_DONE;
	}
	if ( step == jkx::weaponPoseStep_t::PutAway ) {
		shotAnimating = false;
		SetStatus( WP_LOWERING );
		StopSound( SND_CHANNEL_BODY3, false );
		PlayAnim( ANIMCHANNEL_ALL, "putaway", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( step == jkx::weaponPoseStep_t::CheckAnimation && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		SetStatus( WP_HOLSTERED );
		return SRESULT_STAGE( 2 );
	}
	return SRESULT_WAIT;
}

stateResult_t jkxWeaponBaton::State_Idle( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_READY );
		PlayCycle( ANIMCHANNEL_ALL, "idle", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( shotAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		shotAnimating = false;
	}
	bool altFire = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || !owner->GetHeldWeaponInput( altFire ) ||
		 gameLocal.time < nextAttackTime || ( !altFire && !wsfl.attack ) ) {
		return SRESULT_WAIT;
	}
	Strike( );
	return SRESULT_WAIT;
}
