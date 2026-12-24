#include "Vehicle.h"
#include "../../hud/Vehicle.h"

static void VehicleFrameJK3SP( float fraction ) {
	renderSystem->SetColor( colorWhite );
	jkxClassicHud::ClassicPic( 200, 430, 16, 64, "jk3/classic/vehicle_frame", true );
	jkxClassicHud::ClassicPic( 436, 430, -16, 64, "jk3/classic/vehicle_frame", true );
	jkxClassicHud::VehicleTics( 203, 432, 12, fraction, "jk3/classic/vehicle_health_tick" );
}

void jkxClassicHud::DrawClassicEmplaced( const idPlayer &player, const rvVehicle &mount ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	const int  health  = mount.fl.takedamage ? mount.health : player.health;
	const int  maximum = jkx::EmplacedMaximumSP( academy, mount.fl.takedamage, player.inventory.maxHealth,
												 mount.spawnArgs.GetInt( "health", "100" ) );
	if ( academy ) {
		VehicleFrameJK3SP( float( health ) / Max( 1, maximum ) );
		renderSystem->SetColor( colorWhite );
	} else {
		DrawClassicHealthMeter( health, maximum, false );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}

static void VehicleResourcesJK3SP( const jkxMount &mount ) {
	const idDict &args	   = mount.spawnArgs;
	const bool	  animal   = !idStr::Icmp( args.GetString( "veh_type" ), "VH_ANIMAL" );
	const bool	  living   = animal || !idStr::Icmp( args.GetString( "veh_type" ), "VH_FLIER" );
	const int	  recharge = args.GetInt( "veh_turboRecharge" );
	const int	  elapsed  = gameLocal.time - mount.TurboTime( );
	renderSystem->SetColor( elapsed > recharge ? colorGreen : colorRed );
	jkxClassicHud::ClassicPic( 207, 470, 3, jkx::TurboHeightJK3( elapsed, recharge ), "_white", true );
	const int armor = args.GetInt( "veh_armor" );
	VehicleFrameJK3SP( float( mount.health ) / ( living ? 100 : Max( 1, armor ) ) );
	idDict &hud	  = gameLocal.world->spawnArgs;
	bool	flash = hud.GetBool( "VHUDTurboFlag" );
	if ( jkx::VehicleFlashSP( gameLocal.time, mount.TurboTime( ), hud.GetInt( "VHUDFlashTime" ) ) ) {
		flash = !flash;
		hud.SetBool( "VHUDTurboFlag", flash );
		hud.SetInt( "VHUDFlashTime", gameLocal.time + 400 );
	}
	const idVec4 tint = elapsed <= 0 && flash ? idVec4( .953f, .378f, .250f, 1 ) : colorWhite;
	jkxClassicHud::VehicleTics( animal ? 286 : 216, 455, 5,
								mount.Speed( ) / Max( 1.f, args.GetFloat( "veh_speedMax" ) ),
								"jk3/classic/vehicle_turbo_tick", tint );
	if ( !animal ) {
		// CG_DrawVehicleArmor really divides the configured armor by the
		// remaining armor. The upper, nominal shield row shows hull loss.
		jkxClassicHud::VehicleTics( 287, 455, 5, jkx::VehicleArmorSP( armor, mount.health ),
									"jk3/classic/vehicle_armor_tick" );
		// The separate upper/lower weapon banks are disabled in SP. The
		// background of the primary bank is present even with no ammo.
		const int capacity = args.GetInt( "veh_weap1AmmoMax" );
		const int rounds   = args.GetInt( "rounds1", args.GetString( "veh_weap1AmmoMax" ) );
		jkxClassicHud::VehicleTics( 358, 455, 5, capacity > 0 ? float( rounds ) / capacity : 0.f,
									"jk3/classic/vehicle_ammo_tick" );
	}
	renderSystem->SetColor( colorWhite );
}

void jkxClassicHud::DrawVehicleHud( const idPlayer &player, const jkxMount &mount ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idDict &args	 = mount.spawnArgs;
	const bool	  legacy = args.GetBool( "legacy_walker" );
	if ( mount.GetGameTitle( ) == jkx::GAME_JK2 ) {
		const float fraction = idMath::ClampFloat(
			0, 1, float( player.health + mount.health ) / Max( 1, player.inventory.maxHealth + mount.MaxHealth( ) ) );
		renderSystem->SetColor4( 0, 0, 0, 0.3f );
		ClassicPic( 14, 430, 94, 32, "_white" );
		renderSystem->SetColor4( 0, 0.25f, 1, 0.5f );
		ClassicPic( 18, 439, 87 * fraction, 19, "_white" );
		renderSystem->SetColor( colorWhite );
		ClassicPic( 2, 416, 128, 64, "jk2/classic/atst_health_frame" );
	} else if ( legacy ) {
		// G_DriveATST represents the walker's armor and rider's health on
		// one actor. Academy normalizes their sum against the walker alone.
		VehicleFrameJK3SP( float( player.health + mount.health ) / Max( 1, mount.MaxHealth( ) ) );
		renderSystem->SetColor( colorWhite );
	} else {
		VehicleResourcesJK3SP( mount );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
