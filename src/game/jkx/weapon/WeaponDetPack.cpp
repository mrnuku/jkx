#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponDetPack.h"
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

void jkxWeaponDetPack::ProcessTrigger( bool altFire ) {
	if ( remoteAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		remoteAnimating = false;
	}
	if ( altFire ) {
		if ( gameLocal.time >= nextAttackTime ) {
			const int count = gameLocal.isClient ? 0 : jkxDeployedCharge::DetonateDetPacks( owner );
			nextAttackTime	= gameLocal.time + jkxWeaponFire::Profile( jkx::weapon_t::WP_DET_PACK, true ).fireTime;
			weaponPresentation.Fired( *owner, spawnArgs, true, owner->GetEyePosition( ), owner->viewAngles.ToMat3( ),
									  pm_thirdPerson.GetBool( ) ? 0 : owner->entityNumber + 1 );
			PlayAnim( ANIMCHANNEL_ALL, "altfire", 0 );
			remoteAnimating = true;
			if ( cvarSystem->GetCVarBool( "developer" ) ) {
				gameLocal.Printf( "JKX_DETPACK_REMOTE count=%d ammo=%d\n", count, TotalAmmoCount( ) );
			}
		}
		return;
	}
	jkxWeaponTripMine::ProcessTrigger( false );
}
