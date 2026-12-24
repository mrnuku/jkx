#include "../../hud/Vehicle.h"

static void DrawEquipmentBarJK3MP( float x, float y, float height, bool cloak, bool jetpack ) {
	if ( height <= 0 ) {
		return;
	}
	const idMaterial *white = declManager->FindMaterial( "_white" );
	DrawBarBorderMP( x, y, 20, 100, white );
	if ( height > 1 ) {
		// Academy's jetpack fill alone starts at the left edge.
		renderSystem->SetColor( cloak ? idVec4( 0, 0, .6f, .8f ) : idVec4( .5f, 0, 0, .8f ) );
		renderSystem->DrawStretchPic( jetpack ? x : x + 1, y + 101 - height, 19, height - 1, 0, 0, 1, 1, white );
	}
	if ( height < 100 ) {
		renderSystem->SetColor( cloak ? idVec4( .1f, .1f, .3f, .1f ) : idVec4( .5f, .5f, .5f, .1f ) );
		renderSystem->DrawStretchPic( x + 1, y + 1, 19, 100 - height, 0, 0, 1, 1, white );
	}
	renderSystem->SetColor( colorWhite );
}

static void DrawEquipmentGaugesJK3MP( const jkxMultiplayerPlayer &view, const jkxHudState &snapshot ) {
	const bool jetpack = snapshot.jetpackFuel < 100;
	const bool cloak   = snapshot.cloakFuel < 100;
	if ( jetpack ) {
		DrawEquipmentBarJK3MP( 560, 230, jkx::GaugeHeightJK3MP( snapshot.jetpackFuel, 100 ), false, true );
	}
	if ( cloak ) {
		DrawEquipmentBarJK3MP( jkx::GaugeXJK3MP( 560, jetpack, false ), 220,
							   jkx::GaugeHeightJK3MP( snapshot.cloakFuel, 100 ), true, false );
	}
	// CG_Draw2D checks WP_NONE on the emplacement. Only the deployed
	// E-Web qualifies, never an ordinary map gun.
	const jkxEWeb *gun = jkxEWeb::Current( view );
	if ( gun && gun->health > 0 ) {
		DrawEquipmentBarJK3MP( jkx::GaugeXJK3MP( 612, jetpack, cloak ), 290,
							   jkx::GaugeHeightJK3MP( gun->health, jkx::EWebHealth( 0 ) ), false, false );
	}
}

static void DrawVehicleAmmoJK3MP( const idDict &args, int bank, bool dual ) {
	const int capacity = args.GetInt( va( "veh_weap%dAmmoMax", bank ) );
	if ( capacity <= 0 ) {
		return;
	}
	const int rounds = args.GetInt( va( "rounds%d", bank ), va( "%d", capacity ) );
	if ( !dual ) {
		jkxClassicHud::VehicleTics( 358, 455, 5, float( rounds ) / capacity, "jk3/classic/vehicle_ammo_tick" );
		return;
	}
	const int y = bank == 1 ? 455 : 467;
	renderSystem->SetColor( colorWhite );
	jkxClassicHud::ClassicPic( 357, y, 115, 10, "jk3/classic/vehicle_grid2", true );
	// Both dual-bank loops stop before MAX_VHUD_AMMO_TICS even though
	// the menu defines all five tics and the increment uses five.
	const float filled = float( rounds ) / capacity * 5;
	for ( int i = 0; i < 4 && i < filled; ++i ) {
		renderSystem->SetColor4( 1, 1, 1, Min( 1.f, filled - i ) );
		jkxClassicHud::ClassicPic( 358 + 12 * i, y, 14, 10, "jk3/classic/vehicle_ammo_tick", true );
	}
}

bool jkxClassicMatchHud::DrawVehicleHudMP( const idPlayer &player, const jkxMount &mount ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || mount.ReplicaSeatMP( player ) < 0 ) {
		return true;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idDict &args	   = mount.spawnArgs;
	const int	  elapsed  = gameLocal.time - mount.TurboTime( );
	const int	  recharge = args.GetInt( "veh_turboRecharge" );
	renderSystem->SetColor( elapsed > recharge ? colorGreen : colorRed );
	jkxClassicHud::ClassicPic( 207, 470, 3, jkx::TurboHeightJK3( elapsed, recharge ), "_white", true );
	if ( args.GetInt( "veh_weap1Link" ) == 2 || args.GetInt( "veh_weap2Link" ) == 2 ||
		 ( gameLocal.isServer && ( args.GetBool( "weaponLinked1" ) || args.GetBool( "weaponLinked2" ) ) ) ) {
		renderSystem->SetColor( colorCyan );
		jkxClassicHud::ClassicPic( 426, 456, 3, 14, "_white", true );
	}
	renderSystem->SetColor( colorWhite );
	jkxClassicHud::ClassicPic( 200, 430, 16, 64, "jk3/classic/vehicle_frame", true );
	jkxClassicHud::ClassicPic( 436, 430, -16, 64, "jk3/classic/vehicle_frame", true );
	// The arena uses swoopvehiclehud for all mounts. Its shield_tic
	// names denote hull health while armor_tic denotes actual shields.
	jkxClassicHud::VehicleTics( 203, 432, 12, float( mount.health ) / Max( 1, mount.MaxHealth( ) ),
								"jk3/classic/vehicle_health_tick" );
	static int	flashTime = 0;
	static bool flash	  = false;
	if ( flashTime > gameLocal.time + 200 ) {
		flashTime = 0;
		flash	  = false;
	}
	if ( elapsed <= 0 && flashTime < gameLocal.time ) {
		flashTime = gameLocal.time + 200;
		flash	  = !flash;
	}
	const idVec4 speedColor = elapsed <= 0 && flash ? idVec4( .953f, .378f, .25f, 1 ) : colorWhite;
	jkxClassicHud::VehicleTics( 216, 455, 5, mount.Speed( ) / Max( 1.f, args.GetFloat( "veh_speedMax" ) ),
								"jk3/classic/vehicle_turbo_tick", speedColor );
	const int shields = args.GetInt( "veh_shields" );
	jkxClassicHud::VehicleTics( 287, 455, 5, shields > 0 ? float( args.GetInt( "vehShields" ) ) / shields : 0,
								"jk3/classic/vehicle_armor_tick" );
	// The native mount snapshot has no ammunition or optional link state.
	// Do not display a full magazine on remote clients after the pilot fires.
	if ( gameLocal.isServer && *args.GetString( "veh_weap1" ) ) {
		const bool dual = *args.GetString( "veh_weap2" ) != 0;
		DrawVehicleAmmoJK3MP( args, 1, dual );
		if ( dual ) {
			DrawVehicleAmmoJK3MP( args, 2, true );
		}
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
	return !args.GetBool( "veh_hideRider" );
}
