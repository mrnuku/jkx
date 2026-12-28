// Copyright (C) 2026 JKX
#include "../../hud/Vehicle.h"
#include "DamageHud.inl"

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

static void DrawVehicleAmmoJK3MP( const idDict &args, int bank, bool dual, bool warn ) {
	const int capacity = args.GetInt( va( "veh_weap%dAmmoMax", bank ) );
	if ( capacity <= 0 ) {
		return;
	}
	const int rounds = args.GetInt( va( "rounds%d", bank ), va( "%d", capacity ) );
	const char *group  = !dual		 ? "swoopvehiclehud_ammo"
						 : bank == 1 ? "swoopvehiclehud_ammoupper"
									 : "swoopvehiclehud_ammolower";
	const idVec4 tint	= warn ? idVec4( 1, 0, 0, idMath::Sin( gameLocal.time * 0.005f ) * .5f + .5f ) : colorWhite;
	jkxClassicHud::VehicleTics( group, 5, warn ? 1.0f : float( rounds ) / capacity, tint, dual );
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
	jkxClassicHud::VehicleBar( "swoopvehiclehud_turborecharge", elapsed, recharge );
	const bool linked =
		args.GetInt( "veh_weap1Link" ) == 2 || args.GetInt( "veh_weap2Link" ) == 2 ||
		( mount.GaugesReadyJK3MP( ) && ( args.GetBool( "weaponLinked1" ) || args.GetBool( "weaponLinked2" ) ) );
	static bool drawLink = false;
	if ( drawLink != linked && mount.GaugesReadyJK3MP( ) ) {
		drawLink		= linked;
		const char *cue = args.GetString( "snd_linkweaps" );
		if ( *cue ) {
			soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, cue );
		}
	}
	if ( linked ) {
		renderSystem->SetColor( colorCyan );
		jkxClassicHud::VehicleBar( "swoopvehiclehud_weaponslinked" );
	}
	// The arena uses swoopvehiclehud for all mounts. Its shield_tic
	// names denote hull health while armor_tic denotes actual shields.
	jkxClassicHud::VehicleFrame( float( mount.health ) / Max( 1, mount.MaxHealth( ) ) );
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
	jkxClassicHud::VehicleTics( "swoopvehiclehud_speed", 5,
								mount.Speed( ) / Max( 1.f, args.GetFloat( "veh_speedMax" ) ), speedColor );
	const int shields = args.GetInt( "veh_shields" );
	jkxClassicHud::VehicleTics( "swoopvehiclehud_armor", 5,
								shields > 0 ? float( args.GetInt( "vehShields" ) ) / shields : 0 );
	if ( mount.GaugesReadyJK3MP( ) && *args.GetString( "veh_weap1" ) ) {
		const bool dual = *args.GetString( "veh_weap2" ) != 0;
		const jkx::vehicleGaugeMP_t &state	= mount.VehicleGaugesJK3MP( );
		const int					 warn	= state.warningUntil > gameLocal.time ? state.warning : 0;
		idPlayer					*viewer = gameLocal.GetLocalPlayer( );
		if ( warn && viewer == &player &&
			 ( viewer->spawnArgs.GetInt( "hudAmmoWarningUntil" ) != state.warningUntil ||
			   viewer->spawnArgs.GetInt( "hudAmmoWarningBank" ) != warn ) ) {
			viewer->spawnArgs.SetInt( "hudAmmoWarningUntil", state.warningUntil );
			viewer->spawnArgs.SetInt( "hudAmmoWarningBank", warn );
			const char *cue = args.GetString( "snd_noammo" );
			if ( *cue ) {
				soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, cue );
			}
		}
		DrawVehicleAmmoJK3MP( args, 1, dual, warn == 1 );
		if ( dual ) {
			DrawVehicleAmmoJK3MP( args, 2, true, warn == 2 );
		}
	}
	const bool hidden = args.GetBool( "veh_hideRider" );
	if ( hidden ) {
		DrawVehicleDamageMP( player, mount );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
	return !hidden;
}
