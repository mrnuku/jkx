// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../mp/ai/BotHearing.h"
#include "../../Projectile.h"
#include "WeaponDetPack.h"
#include "../mp/Player.h"
#include "DeployedCharge.h"
#include "WeaponTripMine.h"


CLASS_DECLARATION( jkxWeaponTripMine, jkxWeaponDetPack )
END_CLASS

void jkxWeaponDetPack::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( remoteAnimating );
}

void jkxWeaponDetPack::Restore( idRestoreGame *savefile ) {
	savefile->ReadBool( remoteAnimating );
}

void jkxWeaponDetPack::PresentRemoteShot( bool altFire ) {
	if ( !altFire ) {
		jkxWeapon::PresentRemoteShot( false );
		return;
	}
	alternateShot = true;
	weaponPresentation.Fired( *owner, spawnArgs, true, owner->GetEyePosition( ), owner->viewAngles.ToMat3( ),
							  pm_thirdPerson.GetBool( ) ? 0 : owner->entityNumber + 1 );
	if ( gameLocal.isMultiplayer ) {
		// Detonation has no projectile release to run WeaponFireFeedback.
		owner->StartBodyShot( );
		PlayShot( true );
	} else {
		PlayAnim( ANIMCHANNEL_ALL, "altfire", 0 );
		remoteAnimating = true;
	}
}

void jkxWeaponDetPack::ProcessTrigger( bool altFire ) {
	if ( remoteAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		remoteAnimating = false;
	}
	if ( altFire ) {
		if ( gameLocal.time >= nextAttackTime ) {
			if ( gameLocal.isMultiplayer ) {
				// Remote detonation bypasses projectile WeaponFireFeedback.
				jkx::BotSoundEventMP( owner->entityNumber, jkx::botSoundMP_t::Attack );
			}
			const int count = gameLocal.isClient ? 0 : jkxDeployedCharge::FireDetPacks( owner );
			nextAttackTime =
				gameLocal.time + jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_DET_PACK, true ).fireTime;
			PresentRemoteShot( true );
			if ( gameLocal.isClient && owner->IsType( jkxMultiplayerPlayer::Type ) ) {
				static_cast<jkxMultiplayerPlayer *>( owner )->PredictDetPack( false );
			}
			if ( cvarSystem->GetCVarBool( "developer" ) ) {
				gameLocal.Printf( "JKX_DETPACK_REMOTE count=%d ammo=%d\n", count, TotalAmmoCount( ) );
			}
		}
		return;
	}
	const int before = nextAttackTime;
	jkxWeaponTripMine::ProcessTrigger( false );
	if ( gameLocal.isClient && nextAttackTime != before && owner->IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer *>( owner )->PredictDetPack( true );
	}
}
