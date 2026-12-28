// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../vehicle/VehicleStatic.h"
#include "../../Projectile.h"
#include "WeaponEmplaced.h"
#include "../weapon/WeaponFire.h"
#include "Emplaced.h"
#include "../OutcastRandom.h"
#include "../sp/vehicle/EmplacedBurst.h"
#include "../sp/vehicle/EmplacedPolicy.h"

CLASS_DECLARATION( rvVehicleWeapon, jkxWeaponEmplaced )
END_CLASS

void jkxWeaponEmplaced::Spawn( ) {
	currentAmmo				  = 0;
	const char *convertedName = parent->spawnArgs.GetString( "def_emplaced_projectile", "emplaced_retail_projectile" );
	if ( convertedName[ 0 ] != '\0' ) {
		const idDict *converted = gameLocal.FindEntityDefDict( convertedName, false );
		if ( converted != NULL ) {
			projectileDef = converted;
			spawnArgs.Set( "def_projectile", convertedName );
		} else {
			gameLocal.Warning( "JKX: mounted gun '%s' lacks projectile '%s'", parent->GetName( ), convertedName );
			projectileDef = NULL;
		}
	}
}

void jkxWeaponEmplaced::Load( idActor &driver ) {
	// Both releases add the gun's count to AMMO_EMPLACED on every use.
	// The driver keeps any rounds left over on a normal dismount.
	const int amount = parent->spawnArgs.GetInt( "emplaced_ammo", parent->spawnArgs.GetString( "count", "999" ) );
	const int maximum = jkxWeaponFire::AmmoMaximumSP( driver, "ammo_emplaced", 999 );
	currentAmmo		  = jkx::EmplacedAmmo( Max( 0, driver.spawnArgs.GetInt( "ammo_emplaced" ) ), amount, maximum );
	driver.spawnArgs.SetInt( "ammo_emplaced", currentAmmo );
	jointIndex = driver.spawnArgs.GetInt( "emplaced_barrel" ) & 1;
	spawnArgs.SetInt( "emplaced_burst", 0 );
}

static int EmplacedShootThink( idDict &weapon, const rvVehicle &gun, const idActor &driver ) {
	const bool reelo = !idStr::Icmp( driver.spawnArgs.GetString( "npc_class", driver.GetEntityDefName( ) ), "reelo" );
	const int  skill = g_skill.GetInteger( );
	int		   remaining = weapon.GetInt( "emplaced_burst" );
	if ( !reelo ) {
		if ( !remaining ) {
			// Raven calls Q_irand even when the burst bounds are equal.
			remaining = jkx::EmplacedBurstCount( skill ) + jk2::RandomInteger( gameLocal.random, 1 );
		} else {
			--remaining;
		}
		weapon.SetInt( "emplaced_burst", remaining );
	}
	const int jitter =
		!remaining && gun.GetGameTitle( ) == jkx::GAME_JK3 ? jk2::RandomInteger( gameLocal.random, 301 ) - 150 : 0;
	return jkx::EmplacedShotDelay( skill, reelo, remaining, gun.spawnArgs.GetInt( "delay", "200" ),
								   gun.spawnArgs.GetInt( "wait", "800" ), jitter );
}

void jkxWeaponEmplaced::RunPostPhysics( ) {
	if ( !IsActive( ) || !position->IsOccupied( ) ) {
		return;
	}
	idActor	  *driver = position->GetDriver( );
	// SET_WEAPON and target_give write the same driver reserve. The seat
	// HUD needs the new count even during a cooldown or with no trigger.
	if ( driver && !gameLocal.isMultiplayer ) {
		int reserve;
		if ( driver->spawnArgs.GetInt( "ammo_emplaced", "0", reserve ) ) {
			currentAmmo = reserve;
		}
	}
	if ( ( position->mInputCmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) == 0 || gameLocal.time < nextFireTime ) {
		return;
	}
	const bool npc = driver && !driver->IsType( idPlayer::Type );
	if ( npc ) {
		currentAmmo = jkx::EmplacedReserve( parent->GetGameTitle( ) == jkx::GAME_JK3, currentAmmo );
	}
	if ( Fire( ) ) {
		const int interval = npc ? EmplacedShootThink( spawnArgs, *parent.GetEntity( ), *driver ) : fireDelay;
		nextFireTime	   = gameLocal.time + Max( fireDelay, interval );
	}
}

bool jkxWeaponEmplaced::Fire( ) {
	rvVehicle *gun	  = parent.GetEntity( );
	idActor	  *driver = position->GetDriver( );
	if ( gun == NULL || gun->health <= 0 || driver == NULL || driver->health <= 0 || currentAmmo <= 0 ||
		 !gun->IsShootingEnabled( ) || gun->spawnArgs.GetBool( "inactive" ) || projectileDef == NULL ) {
		return false;
	}
	const int barrel = jkx::EmplacedBarrel( static_cast<jkxEmplaced *>( gun )->EWeb( ), jointIndex );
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
	projectile->spawnArgs.Set( "title", jkx::GameTitleName( gun->GetGameTitle( ) ) );
	projectile->spawnArgs.SetInt( "bolt_tail_ms", 75 );
	const bool npc = !driver->IsType( idPlayer::Type );
	if ( npc ) {
		projectile->spawnArgs.SetFloat( "speed", 6000.0f * 0.4f );
		if ( !idStr::Icmp( projectile->spawnArgs.GetString( "def_damage" ), "emplaced_damage" ) ) {
			projectile->spawnArgs.Set( "def_damage", "emplaced_damage_npc" );
		}
		// FX_EmplacedProjectileThink distinguishes the chair's operator.
		// Choose once at launch so dismounting cannot change a bolt in flight.
		const char *shortBolt = projectileDef->GetString( "def_bolt_npc" );
		if ( *shortBolt ) {
			projectile->spawnArgs.Set( "def_bolt", shortBolt );
		}
	}
	projectile->Create( driver, muzzle, forward, gun, driver );
	projectile->Launch( muzzle, forward, vec3_origin, 0.0f, jkx::EmplacedDamageScale( npc ) );
	idAnimator *gunAnimator	  = gun->GetAnimator( );
	const int	fireAnimation = gunAnimator->GetAnim( "fire" );
	if ( fireAnimation != 0 ) {
		gunAnimator->PlayAnim( ANIMCHANNEL_ALL, fireAnimation, gameLocal.time, 0 );
		gunAnimator->ForceUpdate( );
		gun->UpdateVisuals( );
	}
	if ( *gun->spawnArgs.GetString( "fx_emplaced_flash" ) ) {
		gameLocal.PlayEffect( gun->spawnArgs, "fx_emplaced_flash", muzzle, forward.ToMat3( ) );
	}
	const idSoundShader *shot =
		declManager->FindSound( gun->spawnArgs.GetString( "snd_fire", "emplaced_fire" ), false );
	if ( shot != NULL ) {
		gun->StartSoundShader( shot, SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	gameLocal.AlertAI( driver );

	jointIndex ^= 1;
	--currentAmmo;
	driver->spawnArgs.SetInt( "ammo_emplaced", currentAmmo );
	driver->spawnArgs.SetInt( "emplaced_barrel", jointIndex );
	gun->spawnArgs.SetInt( "emplaced_shots", gun->spawnArgs.GetInt( "emplaced_shots" ) + 1 );
	gun->spawnArgs.SetInt( "emplaced_last_barrel", barrel + 1 );
	gun->spawnArgs.SetVector( "emplaced_last_muzzle", muzzle );
	return true;
}

bool jkxWeaponEmplaced::GetNominalShotRay( idVec3 &muzzle, idVec3 &forward ) const {
	rvVehicle *gun = parent.GetEntity( );
	return gun != NULL &&
		   EmplacedMuzzleRay( *gun, jkx::EmplacedBarrel( static_cast<jkxEmplaced *>( gun )->EWeb( ), jointIndex ),
							  muzzle, forward );
}
