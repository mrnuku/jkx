// Copyright (C) 2026 JKX
#include "XWing.h"
#include "../../sp/vehicle/WalkerShot.h"

namespace jkx {
static idEntity *XWingModelJK2SP( const idPlayer &player ) {
	idEntityPtr<idStaticEntity> model;
	if ( !model.SetSpawnId( player.spawnArgs.GetInt( "xWingId" ) ) ||
		 model->spawnArgs.GetInt( "xWingPilot", "-1" ) != player.entityNumber ) {
		return NULL;
	}
	return model.GetEntity( );
}

static void LeaveXWingJK2SP( idPlayer &player, bool select ) {
	if ( idEntity *model = XWingModelJK2SP( player ) ) {
		model->Hide( );
		model->PostEventMS( &EV_Remove, 0 );
	}
	player.spawnArgs.Delete( "xWingId" );
	player.spawnArgs.Delete( "xWingSpeed" );
	player.spawnArgs.Delete( "xWingShot" );
	player.inventory.armor = 0;
	if ( select ) {
		const int saber = player.CanSelectWeapon( "weapon_saber" );
		if ( saber >= 0 && !player.spawnArgs.GetBool( "lock_player_weapons" ) ) {
			player.SelectWeapon( saber, false );
		}
		if ( player.weapon && !player.spawnArgs.GetBool( "xWingHiddenWeapon" ) ) {
			player.weapon->Show( );
		}
	}
	player.spawnArgs.Delete( "xWingHiddenWeapon" );
}

void PilotXWingJK2SP( idPlayer &player ) {
	if ( gameLocal.isMultiplayer || player.GetGameTitle( ) != GAME_JK2 || player.health <= 0 ) {
		return;
	}
	if ( player.spawnArgs.FindKey( "xWingId" ) ) {
		LeaveXWingJK2SP( player, true );
		return;
	}
	if ( player.IsInVehicle( ) || player.noclip || gameLocal.inCinematic || gameLocal.GetCamera( ) ) {
		return;
	}
	const char	  *model = "models/map_objects/ships/x_wing.lwo";
	idRenderModel *shape = renderModelManager->CheckModel( model );
	if ( !shape || shape->IsDefaultModel( ) || !ArsenalDataSP( gameVariant_t::JK2SP, "wp_atst_side" ) ) {
		gameLocal.Warning( "fly_xwing requires %s and Outcast side-gun data", model );
		return;
	}
	// G_PilotXWing changes the player's appearance, not its collision hull.
	// Keep the ship visual only and use the same actor for save and damage.
	idDict args;
	args.Set( "model", model );
	args.SetBool( "noclipmodel", true );
	args.SetInt( "xWingPilot", player.entityNumber );
	args.SetVector( "origin", player.GetPhysics( )->GetOrigin( ) );
	idEntity *ship = gameLocal.SpawnEntityType( *idStaticEntity::Type, &args );
	if ( !ship ) {
		return;
	}
	player.spawnArgs.SetInt( "xWingId", gameLocal.GetSpawnId( ship ) );
	player.spawnArgs.SetInt( "xWingSpeed", 0 );
	player.spawnArgs.SetInt( "ammo_emplaced", jkxWeaponFire::AmmoMaximumSP( player, "ammo_emplaced", 999 ) );
	if ( player.weapon ) {
		player.spawnArgs.SetBool( "xWingHiddenWeapon", player.weapon->IsHidden( ) );
		if ( player.weapon->IsType( jkxWeaponSaber::Type ) ) {
			player.weapon->CleanupWeapon( );
		} else if ( player.weapon->IsType( jkxWeapon::Type ) ) {
			static_cast<jkxWeapon *>( player.weapon )->ReconcileCharge( -1, gameLocal.time );
		} else if ( player.weapon->IsType( jkxWeaponBryar::Type ) ) {
			static_cast<jkxWeaponBryar *>( player.weapon )->ReconcileCharge( -1, gameLocal.time );
		}
		player.weapon->Hide( );
	}
	player.inventory.armor = 200;
}

static void PresentXWingJK2SP( idPlayer &player, idEntity &ship ) {
	const idPhysics *physics = player.GetPhysics( );
	idAngles		 angles	 = player.viewAngles;
	angles.pitch			 = idMath::ClampFloat( -30.0f, 30.0f, angles.pitch );
	angles.roll				 = 0.0f;
	idVec3 velocity			 = physics->GetLinearVelocity( );
	float  speed			 = velocity.Normalize( );
	// CG_Player banks the model according to sideways drift only.
	speed *= idMath::Sin( ( gameLocal.GetMSec( ) + 200 ) * 0.003f );
	angles.roll = Min( speed, 60.0f ) * ( velocity * angles.ToMat3( )[ 1 ] );
	ship.SetOrigin( physics->GetOrigin( ) );
	ship.SetAxis( angles.ToMat3( ) );
}

static void FireXWingJK2SP( idPlayer &player, int buttons ) {
	if ( !( buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) || player.spawnArgs.GetInt( "xWingShot" ) > gameLocal.time ||
		 player.spawnArgs.GetBool( "lock_player_weapons" ) ) {
		return;
	}
	// FireWeapon charges WP_ATST_SIDE for both buttons, but the ship's
	// primary dispatches WP_ATSTMainFire instead of WP_ATSTSideFire.
	const idDict *data = ArsenalDataSP( gameVariant_t::JK2SP, "wp_atst_side" );
	if ( !data ) {
		return;
	}
	const bool alt	   = ( buttons & BUTTON_ZOOM ) != 0;
	const int  reserve = player.spawnArgs.GetInt( "ammo_emplaced" );
	const int  cost	   = data->GetInt( alt ? "source_altenergypershot" : "source_energypershot" );
	if ( !WalkerAmmoAvailableSP( reserve, cost ) ) {
		player.spawnArgs.SetInt( "xWingShot", gameLocal.time + 500 );
		return;
	}
	const int index	 = WalkerBarrelSP( alt, alt );
	idEntity *entity = gameLocal.SpawnEntityDef( WalkerShotSP( index, false ) );
	if ( !entity || !entity->IsType( idProjectile::Type ) ) {
		if ( entity ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		return;
	}
	const idVec3  muzzle	= player.GetPhysics( )->GetOrigin( );
	const idVec3  direction = player.viewAngles.ToForward( );
	idProjectile &shot		= *static_cast<idProjectile *>( entity );
	BindWalkerShotSP( shot, GAME_JK2, index );
	shot.Create( &player, muzzle, direction );
	shot.Launch( muzzle, direction, vec3_origin );
	if ( reserve != -1 ) {
		player.spawnArgs.SetInt( "ammo_emplaced", reserve - cost );
	}
	const int	delay = WalkerRefireSP( true, alt, data->GetInt( alt ? "source_altfiretime" : "source_firetime" ) );
	const float scale = cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( );
	const bool	speed = SpeedActive( gameLocal.time, player.spawnArgs.GetInt( "force_speed_until" ) );
	player.spawnArgs.SetInt( "xWingShot",
							 gameLocal.time + WalkerShotTimeSP( delay, scale, false, speed, false,
																player.spawnArgs.GetBool( "script_player_locked" ) ) );
}
}
