#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"
#include "WeaponDetPack.h"
#include "../DeployedCharge.h"
#include "WeaponTripMine.h"


CLASS_DECLARATION( rvWeaponJKXTripMine, rvWeaponJKXDetPack )
END_CLASS

void rvWeaponJKXDetPack::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( remoteAnimating );
}

void rvWeaponJKXDetPack::Restore( idRestoreGame *savefile ) {
	savefile->ReadBool( remoteAnimating );
}

void rvWeaponJKXDetPack::ProcessTrigger( bool alternate ) {
	if ( remoteAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		remoteAnimating = false;
	}
	if ( alternate ) {
		if ( gameLocal.time >= nextAttackTime ) {
			const int count = idJKXDeployedCharge::DetonateOwned( owner );
			nextAttackTime	= gameLocal.time + 400;
			StartSound( "snd_alt_fire", SND_CHANNEL_WEAPON, 0, false, NULL );
			PlayAnim( ANIMCHANNEL_ALL, "altfire", 0 );
			remoteAnimating = true;
			if ( cvarSystem->GetCVarBool( "developer" ) ) {
				gameLocal.Printf( "JKX_DETPACK_REMOTE count=%d ammo=%d\n", count, TotalAmmoCount( ) );
			}
		}
		return;
	}
	rvWeaponJKXTripMine::ProcessTrigger( false );
}
