// Copyright (C) 2026 JKX
#include "Vehicle.h"
#include "../../hud/Vehicle.h"

void jkxClassicHud::DrawClassicEmplaced( const idPlayer &player, const rvVehicle &mount ) {
	if ( HideStatus( player ) ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	const int  health  = mount.fl.takedamage ? mount.health : player.health;
	const int  maximum = jkx::EmplacedMaximumSP( academy, mount.fl.takedamage, player.inventory.maxHealth,
												 mount.spawnArgs.GetInt( "health", "100" ) );
	if ( academy ) {
		if ( idUserInterface *status = VehicleStatus( "emplaced" ) ) {
			VehicleFrame( *status, float( health ) / Max( 1, maximum ) );
			PaintVehicleStatus( *status );
		}
		renderSystem->SetColor( colorWhite );
	} else {
		DrawClassicHealthMeter( health, maximum, false );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}

static void VehicleResourcesJK3SP( idUserInterface &status, const jkxMount &mount ) {
	const idDict &args	   = mount.spawnArgs;
	const bool	  animal   = !idStr::Icmp( args.GetString( "veh_type" ), "VH_ANIMAL" );
	const bool	  living   = animal || !idStr::Icmp( args.GetString( "veh_type" ), "VH_FLIER" );
	const int	  recharge = args.GetInt( "veh_turboRecharge" );
	const int	  elapsed  = gameLocal.time - mount.TurboTime( );

	jkxClassicHud::VehicleBar( status, elapsed, recharge );
	const int armor = args.GetInt( "veh_armor" );
	jkxClassicHud::VehicleFrame( status, float( mount.health ) / ( living ? 100 : Max( 1, armor ) ) );
	idDict &hud	  = gameLocal.world->spawnArgs;
	bool	flash = hud.GetBool( "VHUDTurboFlag" );
	if ( jkx::VehicleFlashSP( gameLocal.time, mount.TurboTime( ), hud.GetInt( "VHUDFlashTime" ) ) ) {
		flash = !flash;
		hud.SetBool( "VHUDTurboFlag", flash );
		hud.SetInt( "VHUDFlashTime", gameLocal.time + 400 );
	}
	const idVec4 tint = elapsed <= 0 && flash ? idVec4( .953f, .378f, .250f, 1 ) : colorWhite;
	jkxClassicHud::VehicleTics( status, animal ? "animal" : "speed", 5,
								mount.Speed( ) / Max( 1.f, args.GetFloat( "veh_speedMax" ) ), tint );
	if ( !animal ) {
		// CG_DrawVehicleArmor really divides the configured armor by the
		// remaining armor. The upper, nominal shield row shows hull loss.
		jkxClassicHud::VehicleTics( status, "armor", 5, jkx::VehicleArmorSP( armor, mount.health ) );
		// The separate upper/lower weapon banks are disabled in SP. The
		// background of the primary bank is present even with no ammo.
		const int capacity = args.GetInt( "veh_weap1AmmoMax" );
		const int rounds   = args.GetInt( "rounds1", args.GetString( "veh_weap1AmmoMax" ) );
		jkxClassicHud::VehicleTics( status, "ammo", 5, capacity > 0 ? float( rounds ) / capacity : 0.f );
	}
	renderSystem->SetColor( colorWhite );
}

void jkxClassicHud::DrawVehicleHud( const idPlayer &player, const jkxMount &mount ) {
	// Both campaigns put vehicle instruments inside CG_DrawStats, skipped
	// while zoomed. Pickups and selectors use a separate pass.
	if ( HideStatus( player ) ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idDict &args	 = mount.spawnArgs;
	const bool	  legacy = args.GetBool( "legacy_walker" );
	if ( mount.GetGameTitle( ) == jkx::GAME_JK2 ) {
		DrawClassicHealthMeter( player.health + mount.health, player.inventory.maxHealth + mount.MaxHealth( ), false,
								true );
	} else if ( idUserInterface *status = VehicleStatus( legacy ? "walker" : "mount" ) ) {
		if ( legacy ) {
			// G_DriveATST represents the walker's armor and rider's health on
			// one actor. Academy normalizes their sum against the walker alone.
			VehicleFrame( *status, float( player.health + mount.health ) / Max( 1, mount.MaxHealth( ) ) );
		} else {
			VehicleResourcesJK3SP( *status, mount );
		}
		PaintVehicleStatus( *status );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
