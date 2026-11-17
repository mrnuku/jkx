#include "../Game_local.h"
#include "VehicleStatic.h"
#include "../Projectile.h"
#include "WeaponEmplaced.h"

CLASS_DECLARATION( rvVehicleWeapon, rvWeaponJKXEmplaced )
END_CLASS

void rvWeaponJKXEmplaced::Spawn( ) {
	currentAmmo				  = idMath::ClampInt( 0, 1000000, parent->spawnArgs.GetInt( "jkx_emplaced_ammo", "999" ) );
	const char *convertedName = spawnArgs.GetString( "def_jkx_projectile" );
	if ( convertedName[ 0 ] != '\0' ) {
		const idDict *converted = gameLocal.FindEntityDefDict( convertedName, false );
		if ( converted != NULL ) {
			projectileDef = converted;
			spawnArgs.Set( "def_projectile", convertedName );
		}
	}
}

void rvWeaponJKXEmplaced::RunPostPhysics( ) {
	if ( !IsActive( ) || !position->IsOccupied( ) ||
		 ( position->mInputCmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) == 0 || gameLocal.time < nextFireTime ) {
		return;
	}
	if ( Fire( ) ) {
		nextFireTime = gameLocal.time + fireDelay;
	}
}

bool rvWeaponJKXEmplaced::Fire( ) {
	rvVehicle *gun	  = parent.GetEntity( );
	idActor	  *driver = position->GetDriver( );
	if ( gun == NULL || driver == NULL || driver->health <= 0 || currentAmmo <= 0 || !gun->IsShootingEnabled( ) ||
		 gun->spawnArgs.GetBool( "jkx_inactive" ) || projectileDef == NULL ) {
		return false;
	}
	const int barrel = jointIndex & 1;
	idVec3	  muzzle;
	idVec3	  forward;
	if ( !GetNominalShotRay( muzzle, forward ) ) {
		gameLocal.Warning( "JKX: mounted gun '%s' has no valid converted muzzle %d", gun->GetName( ), barrel + 1 );
		currentAmmo = 0;
		return false;
	}
	idEntity *entity = NULL;
	if ( !gameLocal.SpawnEntityDef( *projectileDef, &entity ) || entity == NULL ||
		 !entity->IsType( idProjectile::Type ) ) {
		if ( entity != NULL ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "JKX: mounted gun '%s' cannot create its projectile", gun->GetName( ) );
		currentAmmo = 0;
		return false;
	}
	idProjectile *projectile = static_cast<idProjectile *>( entity );
	projectile->Create( driver, muzzle, forward, gun, driver );
	projectile->Launch( muzzle, forward, vec3_origin );
	idAnimator *gunAnimator	  = gun->GetAnimator( );
	const int	fireAnimation = gunAnimator->GetAnim( "fire" );
	if ( fireAnimation != 0 ) {
		gunAnimator->PlayAnim( ANIMCHANNEL_ALL, fireAnimation, gameLocal.time, 0 );
		gunAnimator->ForceUpdate( );
		gun->UpdateVisuals( );
	}
	const idSoundShader *shot = declManager->FindSound( "jkx_emplaced_fire", false );
	if ( shot != NULL ) {
		gun->StartSoundShader( shot, SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	gameLocal.AlertAI( driver );

	jointIndex = 1 - barrel;
	--currentAmmo;
	gun->spawnArgs.SetInt( "jkx_emplaced_shots", gun->spawnArgs.GetInt( "jkx_emplaced_shots" ) + 1 );
	gun->spawnArgs.SetInt( "jkx_emplaced_last_barrel", barrel + 1 );
	gun->spawnArgs.SetVector( "jkx_emplaced_last_muzzle", muzzle );
	return true;
}

bool rvWeaponJKXEmplaced::GetNominalShotRay( idVec3 &muzzle, idVec3 &forward ) const {
	rvVehicle *gun = parent.GetEntity( );
	return gun != NULL && JKXEmplacedMuzzleRay( *gun, jointIndex & 1, muzzle, forward );
}
