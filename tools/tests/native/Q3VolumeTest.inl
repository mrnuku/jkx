// Copyright (C) 2026 JKX
#include "src/renderer/RangedFog.h"
#include "src/tools/q3converter/Q3Rotor.h"
#include "src/tools/q3converter/Q3Flyby.h"
#include "src/tools/q3converter/Q3RunnerCurve.h"
#include "src/tools/q3converter/Q3RunnerRotation.h"

static_assert( !openq4::FogRamp( 800, 0, 6000 ).Active( ) );
static_assert( openq4::FogRamp( 800, -350, 6000 ).start == 350 );
static_assert( openq4::FogRamp( 800, -350, 6000 ).end == 6000 );
static_assert( openq4::FogRamp( 800, -850, 0 ).start == 799 && openq4::FogRamp( 800, -850, 0 ).end == 800 );
static_assert( openq4::FogRamp( 800, 256, 2000 ).start == 800 );
static_assert( openq4::FogRamp( 800, 1400, 2000 ).start == 600 );
static_assert( openq4::FogRamp( 800, 2400, 2000 ).start == 16 );
constexpr openq4::fogRamp_t zoomFog = openq4::FogRamp( 256, 256, 512 );
static_assert( 0.5f + zoomFog.Bias( ) - 256 * zoomFog.Scale( ) == 0.5f / 256 );
static_assert( 0.5f + zoomFog.Bias( ) - 512 * zoomFog.Scale( ) == 255.5f / 256 );

static_assert( RunnerFullVolume( false, false, true ) == 2048 && RunnerFullVolume( true, false, true ) == 1280 );
static_assert( RunnerFullVolume( false, true, true ) == 80 && RunnerFullVolume( true, true, true ) == 256 );
static_assert( RunnerFullVolume( false, false, false ) == 256 && RunnerFullVolume( true, false, false ) == 256 );
static_assert( RavenSilentDistance( RunnerFullVolume( false, false, false ) ) == 1506 );
static_assert( RavenSilentDistance( RunnerFullVolume( true, false, true ) ) == 2530 );
static_assert( RavenSilentDistance( RunnerFullVolume( false, true, false ) ) == 1330 );
static_assert( RavenSilentDistance( RunnerFullVolume( true, true, false ) ) == 1506 );
static_assert( RunnerTraceCube( { -32, -32, -32, -32, -32, -32 }, { 32, 32, 32, 32, 32, 32 } ) );
static_assert( !RunnerTraceCube( { -32, -32, -32, -32, -32, -16 }, { 32, 32, 32, 32, 32, 32 } ) );
static_assert( !RunnerTraceCube( { }, { } ) );
static_assert( RunnerTraceChild( true, true ) );
static_assert( !RunnerTraceChild( true, false ) && !RunnerTraceChild( false, true ) );
static_assert( RunnerWaterSprayStage( 2, false, false, false ) );
static_assert( RunnerWaterSprayStage( 3, true, true, true ) );
static_assert( RunnerWaterSprayStage( 5, true, false, false ) );
static_assert( !RunnerWaterSprayStage( 0, true, true, true ) );
static_assert( !RunnerWaterSprayStage( 3, true, false, true ) );
static_assert( !RunnerWaterSprayStage( 4, true, true, true ) );
static_assert( RunnerMineStage( 0, false, false, false, false, false, false, false ) );
static_assert( RunnerMineStage( 1, true, false, false, false, false, false, false ) );
static_assert( RunnerMineStage( 2, false, true, false, false, true, false, false ) );
static_assert( RunnerMineStage( 3, false, false, true, false, false, false, false ) );
static_assert( RunnerMineStage( 5, false, false, false, true, false, false, false ) );
static_assert( RunnerMineStage( 6, false, false, false, false, true, false, false ) );
static_assert( RunnerMineStage( 7, false, false, false, false, false, true, false ) );
static_assert( RunnerMineStage( 8, false, false, false, false, false, false, true ) );
static_assert( !RunnerMineStage( 8, false, false, false, false, false, false, false ) );
static_assert( !RunnerMineStage( 9, false, false, false, false, false, false, false ) );
static_assert( RunnerBlastStage( false, false, 5, false, true, false, false ) );
static_assert( RunnerBlastStage( false, true, 5, false, false, true, false ) );
static_assert( RunnerBlastStage( false, true, 6, false, false, true, false ) );
static_assert( !RunnerBlastStage( true, false, 5, false, false, true, false ) );
static_assert( RunnerBlastStage( true, false, 2, true, false, false, false ) );
static_assert( RunnerBlastStage( false, true, 7, false, false, false, true ) );
static_assert( RunnerRocketSheet( 0, true ) && RunnerRocketSheet( 6, true ) && !RunnerRocketSheet( 7, true ) );
static_assert( !RunnerRocketSheet( 6, false ) && RunnerRocketSheet( 7, false ) && RunnerRocketSheet( 13, false ) );
static_assert( RunnerDripShape( false, 0, false, false, false, true ) );
static_assert( RunnerDripShape( false, 1, true, false, false, false ) );
static_assert( RunnerDripShape( false, 2, false, false, true, false ) );
static_assert( RunnerDripShape( true, 1, false, true, false, false ) );
static_assert( !RunnerDripShape( true, 1, true, false, false, false ) );
static_assert( !RunnerDripShape( true, 2, false, false, true, false ) );
static_assert( RunnerSplashShape( 1, 0, false, true, true ) );
static_assert( RunnerSplashShape( 2, 1, true, false, false ) );
static_assert( RunnerSplashShape( 4, 0, false, false, false ) );
static_assert( RunnerSplashShape( 4, 3, true, true, false ) );
static_assert( !RunnerSplashShape( 4, 3, true, true, true ) );
static_assert( !RunnerSplashShape( 2, 1, false, false, false ) );
static_assert( !RunnerSplashShape( 3, 0, false, false, false ) );
static_assert( RunnerAlphaSheetSlot( 0 ) == 0 && RunnerAlphaSheetSlot( 2 ) == 2 );
static_assert( RunnerAlphaSheetSlot( 3 ) == 3 && RunnerAlphaSheetSlot( 6 ) == 3 );
static_assert( RunnerAlphaSheetSlot( 7 ) == 4 && RunnerAlphaSheetSlot( 8 ) == -1 );
static_assert( RunnerTraceCube( { -1, -1, -1, -1, -1, -1 }, { 1, 1, 1, 1, 1, 1 } ) );
static_assert( RunnerWorldVelocity( false, { } ) );
static_assert( !RunnerWorldVelocity( false, { 0, 0, 0, 0, 0, 1 } ) );
static_assert( RunnerWorldVelocity( true, { -5, -5, -5, 5, 5, 5 } ) );
static_assert( SaberRunnerCount( 1, 2, 1, true, false ) && SaberRunnerCount( 1, 1, 2, false, true ) );
static_assert( SaberRunnerCount( 1, 1, 1, false, false ) && !SaberRunnerCount( 1, 1, 1, true, false ) );
static_assert( !SaberRunnerCount( 1, 2, 2, false, true ) && !SaberRunnerCount( 1, 2, 1, false, false ) );
static_assert( RunnerTubeStage( 8, 0, true ) && RunnerTubeStage( 9, 6, true ) );
static_assert( RunnerTubeStage( 8, 7, false ) && RunnerTubeStage( 9, 8, false ) );
static_assert( !RunnerTubeStage( 7, 0, true ) && !RunnerTubeStage( 8, 8, false ) );
static_assert( !RunnerTubeStage( 9, 8, true ) && !RunnerTubeStage( 9, 5, true ) );
static_assert( RunnerSparkCount( 1, 1, 1 ) && RunnerSparkCount( 1, 2, 2 ) );
static_assert( RunnerCallSegments( 1, 2, false ) == 1 && RunnerCallSegments( 3, 3, false ) == 0 );
static_assert( RunnerCallSegments( 16, 16, true ) == 16 && RunnerCallSegments( 16, 17, true ) == 0 );
static_assert( RunnerCallSegments( 33, 33, true ) == 0 && RunnerCallSegments( 1.5f, 1.5f, true ) == 0 );
static_assert( int( RunnerCallDelay( 0, 1500, 15, 16 ) ) == 1406 && RunnerCallDelay( 250, 50, 1, 2 ) == 100 );
static_assert( !RunnerSparkCount( 0, 2, 2 ) && !RunnerSparkCount( 1, 2, 1 ) && !RunnerSparkCount( 1, 3, 3 ) );
static_assert( RunnerSoundPulse( 0, .8f ) && RunnerSoundPulse( 1, 1 ) );
static_assert( !RunnerSoundPulse( -1, 1 ) && !RunnerSoundPulse( 1, 2 ) );
static_assert( RunnerSoundVoices( 2, 2 ) == 2 && RunnerSoundVoices( 0, .8f ) == 1 );
static_assert( !RunnerSoundVoices( 1, 2 ) && !RunnerSoundVoices( 0, 3 ) );
static_assert( RunnerVoiceDelay( 0, 300, 0, 2 ) == 0 && RunnerVoiceDelay( 0, 300, 1, 2 ) == 150 );
static_assert( RunnerVoiceDelay( 300, 51, 1, 2 ) == 124 );

// The TIE bomber has a delayed second voice, unlike the simultaneous
// Outcast huge explosion. Preserve individually sampled ranges too.
static_assert( RunnerVoiceRange( 0, 300, true, 0, 2 ).high == 0 );
static_assert( RunnerVoiceRange( 0, 300, true, 1, 2 ).low == 150 &&
			   RunnerVoiceRange( 0, 300, true, 1, 2 ).high == 150 );
static_assert( RunnerVoiceRange( 0, 0, false, 1, 2 ).high == 0 );
static_assert( RunnerVoiceRange( 300, 600, false, 0, 1 ).low == 300 &&
			   RunnerVoiceRange( 300, 600, false, 0, 1 ).high == 600 );
static_assert( RavenSilentDistance( RunnerFullVolume( false, false, true ) ) == 3298 );

static_assert( RotorModelScale( -1 ) == 1 && RotorModelScale( 0 ) == 1 && RotorModelScale( 100 ) == 1 );
static_assert( RotorModelScale( 1 ) == 0.01f && RotorModelScale( 175.5f ) == 1.75f );
static_assert( RotorModelScale( 1024 ) == RotorModelScale( 1023 ) && RotorModelScale( 1023 ) == 10.23f );

static bool SwitchKey( const char *entity, const char *key ) {
	if ( !entity ) {
		return false;
	}
	const char *end	  = strchr( entity, '}' );
	const char *match = strstr( entity, key );
	return end && match && match < end;
}

static void TestLightSwitches( const char *map, bool academy, bool mp ) {
	Check( SwitchKey( map, "\"ls_12r\" \"az\"" ) && SwitchKey( map, "\"ls_12g\" \"za\"" ) &&
			   SwitchKey( map, "\"ls_12b\" \"mm\"" ) && !SwitchKey( map, "\"ls_0r\"" ) &&
			   !SwitchKey( map, "\"ls_32r\"" ),
		   "world light style channel or reserved slot changed" );
	const char *light	 = NULL;
	const char *dynamic	 = NULL;
	int			switches = 0;
	for ( const char *cursor = map; ( cursor = strstr( cursor, "\"classname\" \"light_switch\"" ) ) != NULL;
		  ++cursor ) {
		Check( SwitchKey( cursor, "\"networkSync\" \"1\"" ) == ( academy && mp ), "light controller replication" );
		if ( SwitchKey( cursor, "\"q3_light_driver\" \"1\"" ) ) {
			continue;
		}
		++switches;
		if ( SwitchKey( cursor, "\"source_classname\" \"light\"" ) ) {
			light = cursor;
		} else if ( SwitchKey( cursor, "\"source_classname\" \"misc_dlight\"" ) ) {
			dynamic = cursor;
		}
	}
	Check( switches == ( mp ? ( academy ? 1 : 0 ) : 2 ), "anonymous light became a switch or receiver count changed" );
	Check(
		( light != NULL ) == ( !mp || academy ) &&
			( !light || ( SwitchKey( light, "\"source_targetname\" \"hangarLamp\"" ) &&
						  SwitchKey( light, "\"style\" \"32\"" ) && SwitchKey( light, "\"switch_style\" \"12\"" ) &&
						  SwitchKey( light, "\"style_off\" \"9\"" ) && SwitchKey( light, "\"spawnflags\" \"4\"" ) ) ),
		"named light lost its switch styles, initial state or title gate" );
	Check( SwitchKey( light, "\"function\" \"jk3::icarus_runner_" ) == ( academy && mp ),
		   "Scripted Academy arena light lost its callback or leaked into another variant" );
	Check( ( dynamic != NULL ) == !mp &&
			   ( !dynamic ||
				 ( SwitchKey( dynamic, "\"source_targetname\" \"movingLamp\"" ) &&
				   SwitchKey( dynamic, "\"source_ownername\" \"cargoLift\"" ) &&
				   SwitchKey( dynamic, "\"count\" \"34\"" ) &&
				   SwitchKey( dynamic, "\"bounceCount\" \"10\"" ) == academy && !SwitchKey( dynamic, "\"style\"" ) &&
				   !SwitchKey( dynamic, "\"switch_style\"" ) && SwitchKey( dynamic, "\"spawnflags\" \"1\"" ) ) ),
		   "misc_dlight owner, initial state or campaign gate changed" );
}

static void TestFlybyMap( const char *map, int first, bool academy, bool mp ) {
	char binding[ 96 ];
	snprintf( binding, sizeof( binding ), "\"name\" \"q3_flyby_%d\"", first + 3 );
	const char *escort = strstr( map, binding );
	Check( !academy && !mp ? escort && SwitchKey( escort, "\"source_script_targetname\" \"x_wing2\"" ) &&
								 SwitchKey( escort, "\"model\" \"models/map_objects/ships/x_wing.lwo\"" ) &&
								 SwitchKey( escort, "\"roff_0_name\" \"roff/yavin_east\"" ) &&
								 SwitchKey( escort, "\"roff_1_name\" \"roff/yavin_west\"" ) &&
								 !SwitchKey( escort, "\"def_flyby\"" ) && !SwitchKey( escort, "\"def_flight\"" )
						   : !escort && !strstr( map, "models/map_objects/ships/x_wing.lwo" ),
		   "passive Outcast escort lost its ROFF owner or acquired TIE behavior" );
	const char *tag	 = "\"classname\" \"flyby\"";
	const char *ship = strstr( map, tag );
	if ( mp ) {
		Check( !ship && !strstr( map, "\"def_flight\"" ) && !strstr( map, "\"def_flyby\"" ),
			   "campaign flyby escaped into an arena" );
		return;
	}
	const char *aliases[] = { "tie1", "wave1_tie1", "tie2" };
	for ( int i = 0; i < ( academy ? 3 : 2 ); ++i ) {
		const bool bomber = i == 2;
		const bool routed = academy ? i != 0 : i == 0;
		char	   alias[ 80 ];
		char	   route[ 80 ];
		snprintf( alias, sizeof( alias ), "\"source_script_targetname\" \"%s\"", aliases[ i ] );
		snprintf( route, sizeof( route ), "\"roff_0_name\" \"tracks/flight_%d\"", first + i );
		Check( SwitchKey( ship, alias ) &&
				   SwitchKey( ship, bomber ? "\"source_model\" \"models/map_objects/ships/tie_bomber.md3\""
										   : "\"source_model\" \"models/map_objects/ships/tie_fighter.md3\"" ) &&
				   SwitchKey( ship, bomber	  ? "\"def_flyby\" \"jk3_fixture_bomber_binding\""
									: academy ? "\"def_flyby\" \"jk3_fixture_fighter_binding\""
											  : "\"def_flyby\" \"jk2_fixture_fighter_binding\"" ),
			   "flyby model, alias or campaign binding changed" );
		Check( !SwitchKey( ship, "\"def_flight\"" ) &&
				   ( routed ? SwitchKey( ship, route ) && SwitchKey( ship, "\"roff_flight\" \"1\"" )
							: !SwitchKey( ship, "\"roff_mover\"" ) ),
			   "flyby acquired a route for another campaign, model or receiver" );
		if ( i == 1 ) {
			Check( SwitchKey( ship, "\"source_spawnflags\" \"4096\"" ) && SwitchKey( ship, "\"health\" \"120\"" ) &&
					   SwitchKey( ship, "\"splashDamage\" \"60\"" ) && SwitchKey( ship, "\"splashRadius\" \"170\"" ),
				   "fighter lost its initial visibility or destructive use gate" );
		}
		ship = ship ? strstr( ship + 1, tag ) : NULL;
	}
	Check( !ship, "flyby dispatch included an inactive model class or an Outcast bomber" );
}

static void TestGhoulMap( const char *map, int first, bool academy, bool mp ) {
	const char *tag		= "\"classname\" \"cinematic_hand_prop\"";
	const char *display = strstr( map, tag );
	if ( mp ) {
		Check( !display && !strstr( map, "\"source_class\" \"misc_model_ghoul\"" ),
			   "campaign skeletal display escaped into an arena" );
		return;
	}
	const char *scales[] = { "2 3 4", "2 2 2", "1 1 1" };
	for ( int i = 0; i < 3; ++i ) {
		char model[ 80 ];
		char scale[ 80 ];
		snprintf( model, sizeof( model ), "\"model\" \"%s_fixture_ghoul_%d\"", academy ? "jk3" : "jk2", first + i );
		snprintf( scale, sizeof( scale ), "\"source_modelscale\" \"%s\"", scales[ i ] );
		Check( SwitchKey( display, "\"source_class\" \"misc_model_ghoul\"" ) && SwitchKey( display, model ) &&
				   SwitchKey( display, scale ) && !SwitchKey( display, "\"health\"" ) &&
				   !SwitchKey( display, "\"anim\"" ),
			   "skeletal display lost per-entity binding, scale precedence or bind pose" );
		if ( !i ) {
			Check( SwitchKey( display, "\"origin\" \"4 8 22\"" ) &&
					   SwitchKey( display, "\"source_origin\" \"4 8 10\"" ) &&
					   SwitchKey( display, "\"source_angles\" \"10 20 30\"" ) && SwitchKey( display, "\"rotation\"" ) &&
					   SwitchKey( display, "\"source_targetname\" \"display\"" ) &&
					   SwitchKey( display, "\"source_script_targetname\" \"displayActor\"" ) &&
					   SwitchKey( display, "\"not_easy\" \"1\"" ),
				   "skeletal display lost floor anchor, orientation or source identity" );
		}
		display = display ? strstr( display + 1, tag ) : NULL;
	}
	Check( !display, "duplicate skeletal display" );
}

static bool WeatherKey( const char *map, int index, const char *suffix, const char *value ) {
	char key[ 256 ];
	snprintf( key, sizeof( key ), "\"weather_%d%s\" \"%s\"", index, suffix, value );
	return SwitchKey( map, key );
}

static void TestWeather( const char *map, int first, bool academy, bool mp ) {
	const char *normal = !academy && mp ? "minDistance 80\nmaxDistance 1330\n" : "minDistance 256\nmaxDistance 1506\n";
	const char *less   = mp		   ? normal
						 : academy ? "minDistance 1280\nmaxDistance 2530\n"
								   : "minDistance 2048\nmaxDistance 3298\n";
	Check( !strcmp( RavenSoundRange( academy, mp ), normal ) && !strcmp( RavenSoundRange( academy, mp, true ), less ),
		   "world effect used voice attenuation or acquired looping" );
	const char *sky = strstr( map, "\"classname\" \"sky_portal\"" );
	Check( ( sky != NULL ) == academy && SwitchKey( sky, "\"origin\" \"4 9 2\"" ) == academy &&
			   SwitchKey( sky, "\"sky_origin\" \"12 -5 16\"" ) == ( academy && mp ) &&
			   SwitchKey( sky, "\"modelscale\" \"0.125\"" ) == ( academy && mp ),
		   "Academy sky view or arena parallax marker crossed variants" );
	Check( SwitchKey( strstr( map, "\"name\" \"q3_fog_2\"" ), "\"onlyfoghere\" \"1\"" ) == ( academy && mp ) &&
			   SwitchKey( strstr( map, "\"name\" \"q3_fog_3\"" ), "\"onlyfoghere\" \"1\"" ) == ( academy && mp ),
		   "Academy portal-only fog must scope global and local fog lights to the sky view" );
	Check( SwitchKey( map, "\"music\" \"music/test.mp3\"" ) &&
			   SwitchKey( map, "\"snd_level_music\" \"sound/fixture/score\"" ) &&
			   !SwitchKey( map, "\"s_shader\" \"sound/fixture/score\"" ),
		   "missing or auto-starting world music" );
	Check( SwitchKey( map, "\"ambient_default\" \"birds\"" ) == ( academy || !mp ) &&
			   SwitchKey( map, "\"ambient_birds_loop\" \"sound/fixture/birds\"" ) == ( academy || !mp ),
		   "global sound set dispatch" );
	Check( SwitchKey( map, "\"distanceCull\" \"1025.75\"" ) == academy,
		   "distanceCull crossed titles or lost its fractional MP value" );
	Check( SwitchKey( strstr( map, "\"name\" \"q3_fog_2\"" ), "/ranged_fog\"" ) == academy &&
			   !SwitchKey( strstr( map, "\"name\" \"q3_fog_1\"" ), "/ranged_fog\"" ) &&
			   !SwitchKey( strstr( map, "\"name\" \"q3_fog_3\"" ), "/ranged_fog\"" ) &&
			   SwitchKey( map, "\"linFogStart\" \"175.5\"" ) == ( academy && !mp ),
		   "only the final global Academy volume may receive ranged fog" );
	Check( SwitchKey( map, "\"fogstart\" \"348.25\"" ) == ( academy && mp ) &&
			   SwitchKey( map, "\"radarrange\" \"4100.5\"" ) == ( academy && mp ),
		   "Academy client world settings lost precision or crossed variants" );
	Check( SwitchKey( map, "\"breath\" \"3\"" ) == ( academy && !mp ) &&
			   SwitchKey( map, "\"fx_breath\" \"effects/fixture/breath\"" ) == ( academy && !mp ) &&
			   SwitchKey( map, "\"fx_waterbreath\" \"effects/fixture/waterbreath\"" ) == ( academy && !mp ),
		   "Academy campaign breath mode or effect bindings crossed title/mode" );
	Check( SwitchKey( map, "\"mtr_haze\" \"fixture/haze\"" ) == !mp &&
			   SwitchKey( map, "\"fx_saber_fizz\" \"effects/fixture/saber_fizz\"" ) == !mp &&
			   SwitchKey( map, "\"fx_acid_fizz\" \"effects/fixture/acid_fizz\"" ) == academy &&
			   SwitchKey( map, "\"mtr_haze2\" \"fixture/haze2\"" ) == !mp &&
			   SwitchKey( map, "\"fx_huge_lightning\" \"effects/fixture/strike\"" ) == ( academy && !mp ) &&
			   SwitchKey( map, "\"fx_lightning_impact\" \"effects/fixture/impact\"" ) == ( academy && !mp ) &&
			   SwitchKey( map, "\"snd_thunder_close2\" \"sound/fixture/close2\"" ) == ( academy && !mp ) &&
			   SwitchKey( map, "\"global_fog\" \"q3_fog_2\"" ) == ( academy && !mp ) &&
			   !strstr( map, "\"global_fog\" \"q3_fog_3\"" ),
		   "weather dependencies or global fog selection" );
	if ( mp && !academy ) {
		Check( !strstr( map, "\"weather_" ) && !strstr( map, "\"mtr_rain\"" ), "Outcast arena acquired weather" );
		return;
	}
	Check( WeatherKey( map, first, "", academy ? "fx_snow 0 0 0 0 0 0" : "fx_snow 0 1000 0 0 0 0" ) &&
			   WeatherKey( map, first + 1, "", academy ? "fx_rain 0 0 0 0 0 0" : "fx_rain 0 500 0 0 0 0" ) &&
			   WeatherKey( map, first + 1, "_fields", "0" ) &&
			   WeatherKey( map, first + 2, "", "fx_rain 4 0 0 0 0 0" ) &&
			   WeatherKey( map, first + 2, "_fields", "3" ) && WeatherKey( map, first + 2, "_flashdelay", "3000" ) &&
			   SwitchKey( map, "\"mtr_rain\" \"textures/fixture/rain\"" ),
		   "weather count defaults, flags, explicit zero or material binding" );
	Check( WeatherKey( map, first + 3, "", "fx_wind 2 0 0 90 0 500" ) == academy &&
			   WeatherKey( map, first + 4, "", "fx_spacedust 0 123 0 0 0 0" ) == ( academy && mp ) &&
			   WeatherKey( map, first + 5, "_origin", "2 4 6" ) == !mp &&
			   WeatherKey( map, first + 5, "_radius", "3000" ) == !mp,
		   "weather spawner crossed variant boundary" );
	// The fixture gives both inline models zero bounds and non-zero hulls. The
	// arena renderer reads those bounds directly. Campaign collision pads them.
	Check( WeatherKey( map, first + 6, "_bounds", mp ? "0 0 0 0 0 0" : "-1 -1 -1 1 1 1" ) == academy &&
			   WeatherKey( map, first + 7, "", "fx_wind_zone 0 0 5 10 15 0" ) == ( academy && !mp ) &&
			   WeatherKey( map, first + 7, "_bounds", "-1 -1 -1 1 1 1" ) == ( academy && !mp ) &&
			   WeatherKey( map, first + 8, "", "fx_puff 0 1000 0 0 0 0" ) == ( academy && !mp ) &&
			   WeatherKey( map, first + 8, "_puff3", "blowing low 3" ) == ( academy && !mp ) &&
			   WeatherKey( map, first + 8, "_puff4", "blowing duration 5" ) == ( academy && !mp ),
		   "campaign weather zone, wind vector or ordered puff settings" );
}

static void TestStaticModelPose( fixture_t fixture ) {
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname misc_model_static angles \"0 0 180\" angle -2 modelscale_vec \"2 3 4\" modelscale 5 zoffset 48 }\n"
		"{ classname misc_model_static angle -2 angles \"7 8 9\" modelscale_vec \"2 3 4\" }\n"
		"{ classname misc_model_static angles \"7 8 9\" angle 0 }\n"
		"{ classname misc_model_static modelscale_vec \"0 2 0\" modelscale 0 }\n"
		"{ classname misc_model_static modelscale \"1.75 2 3\" }\n"
		"{ classname misc_model_static modelscale_vec 1.25 modelscale 1.5 }\n"
		"{ classname misc_model_static modelscale_vec 1.25 modelscale 0 }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid static model fixture" );
	for ( int variant = 0; variant < 4; ++variant ) {
		const bool		  arena	  = ( variant & 1 ) != 0;
		const bool		  academy = variant >= 2;
		mapScriptRunner_t first	  = { };
		first.origin[ 2 ]		  = 12;
		Check( ReadPlacedTransform( entities, 1, first, academy, arena ) &&
				   first.placedAngles[ 1 ] == ( academy ? -2 : 0 ) &&
				   first.placedAngles[ 2 ] == ( academy && !arena ? 0 : 180 ) && first.placedScale[ 0 ] == 5 &&
				   first.placedScale[ 1 ] == 5 && first.placedScale[ 2 ] == 5 && first.origin[ 2 ] == 12 &&
				   first.placedCullOffset == ( academy ? 48 : 0 ),
			   "Taspir static model scalar precedence, roll and cull sample" );
		Check( first.academyStatic == academy && ( !academy || ( first.placedCullScale[ 0 ] == ( arena ? 2 : 5 ) &&
																 first.placedCullScale[ 2 ] == ( arena ? 4 : 5 ) ) ),
			   "Academy campaign uses uniform scale for culling and arena preserves the raw vector" );
		mapScriptRunner_t second = { };
		Check( ReadPlacedTransform( entities, 2, second, academy, arena ) && second.placedAngles[ 0 ] == 7 &&
				   second.placedAngles[ 1 ] == ( academy && arena ? -2 : 8 ) && second.placedAngles[ 2 ] == 9 &&
				   second.placedScale[ 0 ] == 2 && second.placedScale[ 1 ] == 3 && second.placedScale[ 2 ] == 4,
			   "static vector after scalar yaw" );
		mapScriptRunner_t third = { };
		Check( ReadPlacedTransform( entities, 3, third, academy, arena ) &&
				   third.placedAngles[ 0 ] == ( academy && !arena ? 0 : 7 ) &&
				   third.placedAngles[ 1 ] == ( academy && !arena ? 0 : 8 ) &&
				   third.placedAngles[ 2 ] == ( academy && !arena ? 0 : 9 ),
			   "static zero yaw override" );
		Check( !academy || ( third.placedCullScale[ 0 ] == ( arena ? 0 : 1 ) && third.placedScale[ 0 ] == 1 ),
			   "absent arena scale vector must not enlarge the cutoff or collapse the displayed mesh" );
		mapScriptRunner_t fourth = { };
		Check( ReadPlacedTransform( entities, 4, fourth, academy, arena ) && fourth.placedScale[ 0 ] == 1 &&
				   fourth.placedScale[ 1 ] == 2 && fourth.placedScale[ 2 ] == 1,
			   "zero scale components leave the corresponding model axes unchanged" );
		mapScriptRunner_t cliff = { };
		Check( ReadPlacedTransform( entities, 5, cliff, academy, arena ) == ( academy && !arena ) &&
				   ( !academy || arena ||
					 ( cliff.placedScale[ 0 ] == 1.75f && cliff.placedScale[ 1 ] == 1.75f &&
					   cliff.placedScale[ 2 ] == 1.75f && cliff.placedCullScale[ 2 ] == 1.75f ) ),
			   "Academy campaign reads only the first scalar from a modelscale triplet" );
		mapScriptRunner_t coupling = { };
		Check( ReadPlacedTransform( entities, 6, coupling, academy, arena ) == ( academy && !arena ) &&
				   ( !academy || arena ||
					 ( coupling.placedScale[ 0 ] == 1.5f && coupling.placedScale[ 1 ] == 1.5f &&
					   coupling.placedScale[ 2 ] == 1.5f && coupling.placedCullScale[ 0 ] == 1.5f ) ),
			   "Academy campaign uniform scale overrides a partial vector for display and culling" );
		Check( !ReadPlacedTransform( entities, 7, coupling, academy, arena ),
			   "a partial scale vector without a uniform override must fail" );
	}
}

static void TestFighterTrain( fixture_t fixture ) {
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname func_train model *1 spawnflags 2049 health 10 target start target3 destroyed linear 1 }\n"
		"{ classname func_train model *2 spawnflags 1 target start modelAngles \"0 90 0\" model2 "
		"models/map_objects/ships/tie_fighter.md3 }\n"
		"{ classname path_corner origin \"16 32 48\" targetname start target end }\n"
		"{ classname path_corner origin \"32 64 96\" targetname end }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid train fighter fixture" );
	for ( int variant = 0; variant < 4; ++variant ) {
		mapSettings_t settings;
		settings.multiplayerArena	  = ( variant & 1 ) != 0;
		settings.academyScene		  = variant >= 2;
		settings.jk2Campaign		  = variant == 0;
		settings.assetNamespace		  = settings.academyScene ? "jk3" : "jk2";
		settings.campaignModelStem	  = "fixture";
		settings.entities			  = &entities;
		idList<mapVolumeCue_t> cues;
		const mapVolumeCue_t   secondary = { 2, "model2", "models/fixture/secondary.lwo" };
		cues.Append( secondary );
		settings.volumeCues			  = &cues;
		mapScriptRunner_t trains[ 2 ] = { };
		for ( int j = 0; j < 2; ++j ) {
			trains[ j ].sourceEntity  = j + 1;
			trains[ j ].usableModel	  = j + 1;
			trains[ j ].brushTrain	  = true;
			trains[ j ].scriptedMover = true;
		}
		trains[ 0 ].collisionOnlyMover = !settings.multiplayerArena;
		settings.scriptRunners		   = trains;
		settings.scriptRunnerCount	   = 2;
		testFile_t	output;
		mapReport_t report;
		Check( WriteMap( bsp, 0, output, settings, report ), "train fighter conversion" );
		output.bytes.Append( 0 );
		const char *map		 = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		const char *ship	 = strstr( map, "\"name\" \"q3_mover_1\"" );
		const char *ordinary = strstr( map, "\"name\" \"q3_mover_2\"" );
		Check( ship && ordinary && !strstr( map, "\"classname\" \"flyby\"" ) &&
				   !SwitchKey( ordinary, "\"def_flight\"" ),
			   "duplicate train rendering or model2-only fighter" );
		Check( SwitchKey( ordinary, "\"model2\" \"models/fixture/secondary.lwo\"" ) &&
				   SwitchKey( ordinary, "\"bmodel\" \"1\"" ) && !SwitchKey( ship, "\"model2\"" ) &&
				   SwitchKey( ordinary, "\"modelAngles\" \"0 90 0\"" ) == ( variant == 2 ),
			   "model2 follows its brush, with a separate Academy campaign angle offset" );
		if ( settings.multiplayerArena ) {
			Check( !strstr( map, "\"def_flight\"" ), "campaign train fighter leaked to multiplayer" );
			continue;
		}
		Check( SwitchKey( ship, settings.academyScene ? "\"def_flight\" \"jk3_fixture_fighter_binding\""
													  : "\"def_flight\" \"jk2_fixture_fighter_binding\"" ) &&
				   SwitchKey( ship, "fixture_fighter.lwo" ) && SwitchKey( ship, "fixture_clip_b1.lwo" ) &&
				   SwitchKey( ship, "\"health\" \"10\"" ) && SwitchKey( ship, "\"source_target3\" \"destroyed\"" ) &&
				   SwitchKey( ship, "\"source_target\" \"start\"" ),
			   "train fighter lost media, collision or targets" );
	}
}

static void TestBreakableChunks( fixture_t fixture ) {
	const char source[] = "{ classname worldspawn }\n"
						  "{ classname misc_model_breakable model models/test.md3 health 40 material 7 radius 1.5 }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid prop chunk fixture" );
	mapScriptRunner_t prop = { };
	prop.sourceEntity	   = 1;
	idStr::Copynz( prop.sourceModelClass, "misc_model_breakable", sizeof( prop.sourceModelClass ) );
	idStr::Copynz( prop.placedModel, "models/test.lwo", sizeof( prop.placedModel ) );
	idList<mapVolumeCue_t> cues;
	const mapVolumeCue_t   bank = { 1, "def_chunks", "fixture_chunks" };
	const mapVolumeCue_t   mesh = { 1, "model_chunk", "models/test_c1.lwo" };
	cues.Append( bank );
	cues.Append( mesh );
	for ( int variant = 0; variant < 4; ++variant ) {
		mapSettings_t settings;
		settings.multiplayerArena  = ( variant & 1 ) != 0;
		settings.academyScene	   = variant >= 2;
		settings.jk2Campaign	   = variant == 0;
		settings.assetNamespace	   = settings.academyScene ? "jk3" : "jk2";
		settings.campaignModelStem = "fixture";
		settings.entities		   = &entities;
		settings.volumeCues		   = &cues;
		settings.scriptRunners	   = &prop;
		settings.scriptRunnerCount = 1;
		testFile_t	output;
		mapReport_t report;
		Check( WriteMap( bsp, 0, output, settings, report ), "prop chunk conversion" );
		output.bytes.Append( 0 );
		const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		if ( settings.multiplayerArena ) {
			Check( !strstr( map, "fixture_chunks" ) && !strstr( map, "test_c1" ), "campaign prop debris in arena" );
		} else {
			const char *model = strstr( map, "\"name\" \"q3_prop_1\"" );
			Check( model && SwitchKey( model, "\"def_chunks\" \"fixture_chunks\"" ) &&
					   SwitchKey( model, "\"model_chunk\" \"models/test_c1.lwo\"" ) &&
					   SwitchKey( model, "\"material\" \"7\"" ) && SwitchKey( model, "\"radius\" \"1.5\"" ),
				   "lost custom campaign model debris" );
		}
	}
}

static void TestSiegeHealing( fixture_t fixture ) {
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname func_breakable model *1 health 400 showhealth 1 healingclass smuggler healingrate 250 "
		"numchunks 3 chunksize 0.5 material 7 }\n"
		"{ classname emplaced_gun origin \"0 32 64\" healingclass \"Rebel Light Tech\" healingrate 200 }\n"
		"{ classname misc_turret origin \"64 32 64\" health 120 showhealth 1 healingclass \"Imperial Tech\" "
		"healingrate 350 }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid Siege repair fixture" );
	mapScriptRunner_t brush = { };
	brush.sourceEntity		= 1;
	brush.usableModel		= 1;
	brush.breakable			= true;
	brush.siegeBrush		= true;
	brush.breakableHealth	= 400;
	brush.showHealth		= true;
	idList<mapVolumeCue_t> cues;
	const mapVolumeCue_t   repair	= { 1, "snd_healing", "sound/jk3/repair" };
	const mapVolumeCue_t   turret	= { 3, "snd_healing", "sound/jk3/turret_repair" };
	const mapVolumeCue_t   healed	= { 0, "snd_med_healed", "sound/jk3/healed" };
	const mapVolumeCue_t   supplied = { 0, "snd_med_supplied", "sound/jk3/supplied" };
	const mapVolumeCue_t   chunks	= { 1, "def_chunks", "jk3_fixture_chunks" };
	cues.Append( chunks );
	cues.Append( repair );
	cues.Append( turret );
	cues.Append( healed );
	cues.Append( supplied );
	const mapVolumeCue_t supply = { 0, "def_ammo_all", "jk3_fixture_ammo_all" };
	cues.Append( supply );
	for ( int variant = 0; variant < 4; ++variant ) {
		mapSettings_t settings;
		settings.multiplayerArena  = ( variant & 1 ) != 0;
		settings.academyScene	   = variant >= 2;
		settings.jk2Campaign	   = variant == 0;
		settings.assetNamespace	   = settings.academyScene ? "jk3" : "jk2";
		settings.campaignModelStem = "fixture";
		settings.entities		   = &entities;
		settings.volumeCues		   = &cues;
		if ( settings.multiplayerArena ) {
			settings.scriptRunners	   = &brush;
			settings.scriptRunnerCount = 1;
		}
		testFile_t	output;
		mapReport_t report;
		Check( WriteMap( bsp, 0, output, settings, report ), "Siege repair receiver conversion" );
		output.bytes.Append( 0 );
		const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		if ( settings.multiplayerArena ) {
			const char *cue = strstr( map, "\"def_chunks\"" );
			Check( cue && !strstr( cue + 1, "\"def_chunks\"" ), "missing or duplicated brush debris binding" );
		}
		if ( variant != 3 ) {
			Check( !strstr( map, "healing" ) && !strstr( map, "snd_med_" ) && !strstr( map, "def_ammo_all" ),
				   "Siege repair leaked to another variant" );
			continue;
		}
		const char *wall  = strstr( map, "\"name\" \"q3_breakable_1\"" );
		const char *chair = strstr( map, "\"name\" \"q3_emplaced_2\"" );
		const char *gun	  = strstr( map, "\"name\" \"q3_arena_turret_3\"" );
		Check( SwitchKey( map, "\"snd_med_healed\" \"sound/jk3/healed\"" ) &&
				   SwitchKey( map, "\"snd_med_supplied\" \"sound/jk3/supplied\"" ) &&
				   SwitchKey( map, "\"def_ammo_all\" \"jk3_fixture_ammo_all\"" ),
			   "missing Siege supply loops" );
		Check( wall && SwitchKey( wall, "\"healingclass\" \"smuggler\"" ) &&
				   SwitchKey( wall, "\"def_chunks\" \"jk3_fixture_chunks\"" ) &&
				   SwitchKey( wall, "\"mass\" \"0.5\"" ) && !SwitchKey( wall, "\"radius\"" ) &&
				   SwitchKey( wall, "\"material\" \"7\"" ) && SwitchKey( wall, "\"healingrate\" \"250\"" ) &&
				   SwitchKey( wall, "\"snd_healing\" \"sound/jk3/repair\"" ),
			   "missing Siege brush repair" );
		Check( chair && SwitchKey( chair, "\"healingclass\" \"Rebel Light Tech\"" ) &&
				   SwitchKey( chair, "\"healingrate\" \"200\"" ) && !SwitchKey( chair, "\"snd_healing\"" ),
			   "emplaced repair lost class or borrowed another receiver's sound" );
		Check( gun && SwitchKey( gun, "\"healingclass\" \"Imperial Tech\"" ) &&
				   SwitchKey( gun, "\"healingrate\" \"350\"" ) &&
				   SwitchKey( gun, "\"snd_healing\" \"sound/jk3/turret_repair\"" ),
			   "missing Siege turret repair" );
	}
}

static void TestAsteroidField( fixture_t fixture ) {
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname trigger_asteroid_field model *1 origin \"90 40 30\" count 4 speed 987 target rocks }\n"
		"{ classname func_rotating model *2 targetname rocks spawnflags 2 speed 70 health 8 dmg 6 "
		"model2 models/rocks.md3 model2scale 125 radius 2 numchunks 5 chunksize 0.75 material 5 "
		"playfx chunks/rockbreaklg delay 250 wait 300 splashDamage 12 splashRadius 40 "
		"targetShaderName textures/wall targetShaderNewName textures/wall2 }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	unsigned char *zone = fixture.lumps[ LUMP_MODELS ].Ptr( ) + 40;
	PutFloat( zone, -20.0f );
	PutFloat( zone + 12, 60.0f );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid asteroid fixture" );
	mapScriptRunner_t rock = { };
	rock.sourceEntity	   = 2;
	rock.periodicMover	   = true;
	rock.scriptedMover	   = true;
	rock.usableModel	   = 2;
	memcpy( rock.targetName, "rocks", sizeof( "rocks" ) );
	idList<mapVolumeCue_t> cues;
	const mapVolumeCue_t   bindings[] = { { 2, "model2", "models/jk3/rocks_1.25x.lwo" },
										  { 2, "def_chunks", "jk3_fixture_chunks" },
										  { 2, "fx_break", "effects/jk3/fixture_chunks_rockbreaklg" },
										  { 2, "snd_explode", "sound/jk3/fixture_cargo" } };
	for ( const mapVolumeCue_t &binding : bindings ) {
		cues.Append( binding );
	}
	for ( int variant = 0; variant < 4; ++variant ) {
		mapSettings_t settings;
		settings.multiplayerArena  = ( variant & 1 ) != 0;
		settings.academyScene	   = variant >= 2;
		settings.jk2Campaign	   = variant == 0;
		settings.assetNamespace	   = settings.academyScene ? "jk3" : "jk2";
		settings.campaignModelStem = "fixture";
		settings.entities		   = &entities;
		settings.scriptRunners	   = &rock;
		// ExportMoverModels emits an ordinary unscaled rotor in the other
		// variants. Only the Academy arena has the scaled asteroid template.
		idStr::Copynz( cues[ 0 ].shader, variant == 3 ? bindings[ 0 ].shader : "models/fixture/rocks.lwo",
					   sizeof( cues[ 0 ].shader ) );
		settings.volumeCues		   = &cues;
		settings.scriptRunnerCount = 1;
		testFile_t defs;
		settings.asteroidDefs = &defs;
		testFile_t	output;
		mapReport_t report;
		Check( WriteMap( bsp, 0, output, settings, report ), "asteroid field conversion" );
		output.bytes.Append( 0 );
		defs.bytes.Append( 0 );
		const char *map		 = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		const char *field	 = strstr( map, "\"classname\" \"asteroid_field\"" );
		const char *mover	 = strstr( map, "\"classname\" \"world_periodic\"" );
		const char *def		 = reinterpret_cast<const char *>( defs.bytes.Ptr( ) );
		const char *identity = mover ? strstr( mover, "\"q3_source_entity\" \"2\"" ) : NULL;
		Check( SwitchKey( mover, "\"source_targetname\" \"rocks\"" ) && identity &&
				   !SwitchKey( identity + 1, "\"q3_source_entity\"" ),
			   "duplicate or missing template identity" );
		if ( variant != 3 ) {
			Check( !field && !*def && !strstr( map, "\"asteroid_def\"" ) && !strstr( map, "\"def_chunks\"" ) &&
					   !strstr( map, "rocks_1.25x.lwo" ) &&
					   SwitchKey( mover, "\"model2\" \"models/fixture/rocks.lwo\"" ),
				   "asteroids outside Academy MP" );
			continue;
		}
		Check( SwitchKey( field, "\"origin\" \"20 0 0\"" ) && SwitchKey( field, "\"mins\" \"-41 -1 -1\"" ) &&
				   SwitchKey( field, "\"maxs\" \"41 1 1\"" ) && SwitchKey( field, "\"count\" \"4\"" ) &&
				   SwitchKey( field, "\"speed\" \"987\"" ) && SwitchKey( field, "\"source_target\" \"rocks\"" ),
			   "asteroid field lost local bounds or parameters" );
		Check( SwitchKey( mover, "\"asteroid_def\" \"jk3_fixture_asteroid_2\"" ) &&
				   SwitchKey( mover, "\"delay\" \"250\"" ) && SwitchKey( mover, "\"wait\" \"300\"" ) &&
				   SwitchKey( mover, "\"snd_explode\" \"sound/jk3/fixture_cargo\"" ) && !strstr( def, "snd_explode" ) &&
				   !strstr( def, "splashDamage" ) && SwitchKey( def, "entityDef jk3_fixture_asteroid_2" ) &&
				   SwitchKey( def, "\"inherit\" \"world_periodic\"" ) &&
				   SwitchKey( def, "\"source_classname\" \"func_rotating\"" ) &&
				   SwitchKey( def, "\"source_spawnflags\" \"2\"" ) && SwitchKey( def, "\"health\" \"8\"" ) &&
				   SwitchKey( def, "\"dmg\" \"6\"" ) && SwitchKey( def, "\"model\" \"models/jk3/fixture_b2.lwo\"" ) &&
				   SwitchKey( def, "\"clipmodel\" \"q3_usable_clip_2\"" ) && !strstr( def, "source_targetname" ) &&
				   !strstr( def, "q3_source_entity" ),
			   "asteroid clone media, damage or source identity" );
		const char *const common[] = { "\"model2\" \"models/jk3/rocks_1.25x.lwo\"",
									   "\"model2scale\" \"125\"",
									   "\"def_chunks\" \"jk3_fixture_chunks\"",
									   "\"radius\" \"2\"",
									   "\"mass\" \"0.75\"",
									   "\"material\" \"5\"",
									   "\"fx_break\" \"effects/jk3/fixture_chunks_rockbreaklg\"",
									   "\"playfx\" \"chunks/rockbreaklg\"" };
		for ( const char *key : common ) {
			Check( SwitchKey( mover, key ) && SwitchKey( def, key ), "rotor and asteroid lost shared media" );
		}
	}
}

static void TestSecurityCameraMap( const char *map, bool academy, bool mp ) {
	const char *head = strstr( map, "\"classname\" \"security_camera\"" );
	const char *base = strstr( map, "\"name\" \"q3_security_camera_base_34\"" );
	if ( !academy || mp ) {
		Check( !head && !base, "Academy campaign security camera crossed title or session dispatch" );
		return;
	}
	const char *second = head ? strstr( head + 1, "\"classname\" \"security_camera\"" ) : NULL;
	Check(
		SwitchKey( head, "\"source_targetname\" \"eye\"" ) && SwitchKey( head, "\"source_target\" \"fixed\"" ) &&
			SwitchKey( head, "\"aim_origin\" \"20 21 22\"" ) && SwitchKey( head, "\"source_target2\" \"camera1\"" ) &&
			SwitchKey( head, "\"source_target3\" \"entered\"" ) && SwitchKey( head, "\"source_target4\" \"left\"" ) &&
			SwitchKey( head, "\"security_close_target\" \"destroyed\"" ) && SwitchKey( head, "\"spawnflags\" \"1\"" ),
		"security camera lost its aim, cycle, entry, exit or destruction bindings" );
	Check( SwitchKey( head, "\"model\" \"models/jk3/fixture_security_camera_head.lwo\"" ) &&
			   SwitchKey( head, "\"snd_security_move\" \"sound/jk3/fixture_security_camera\"" ) &&
			   SwitchKey( head, "\"source_angles\" \"10 20 30\"" ) && SwitchKey( head, "\"angles\" \"10 20 30\"" ) &&
			   SwitchKey( head, "\"security_wait_ms\" \"500\"" ) &&
			   SwitchKey( base, "\"model\" \"models/jk3/fixture_security_camera_base.lwo\"" ) &&
			   SwitchKey( base, "\"angles\" \"10 20 30\"" ) && SwitchKey( base, "\"solid\" \"0\"" ) &&
			   SwitchKey( base, "\"origin\" \"18 19 36\"" ),
		   "security camera lost its pose, default cooldown or separate raised base" );
	const char *secondBase = strstr( map, "\"name\" \"q3_security_camera_base_50\"" );
	Check( SwitchKey( second, "\"source_targetname\" \"camera1\"" ) &&
			   SwitchKey( second, "\"aim_origin\" \"24 25 26\"" ) &&
			   SwitchKey( second, "\"security_wait_ms\" \"750\"" ) &&
			   SwitchKey( secondBase, "\"origin\" \"8 6 18\"" ) &&
			   !strstr( second + 1, "\"classname\" \"security_camera\"" ),
		   "security camera cycle destination lost its info_notnull aim, explicit cooldown or base" );
}

static void TestLightningVolumes( fixture_t fixture ) {
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname trigger_lightningstrike model *1 lightningfx custom/missing targetname unbound dmg 40 }\n"
		"{ classname trigger_lightningstrike model *2 lightningfx env/huge_lightning targetname storm spawnflags 1 }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid lightning fixture" );
	idList<mapVolumeCue_t> cues;
	const mapVolumeCue_t   strike = { 2, "fx_strike", "effects/jk3/fixture_strike" };
	const mapVolumeCue_t   impact = { 2, "fx_impact", "effects/jk3/fixture_impact" };
	cues.Append( strike );
	cues.Append( impact );
	for ( int variant = 0; variant < 4; ++variant ) {
		mapSettings_t settings;
		settings.multiplayerArena = ( variant & 1 ) != 0;
		settings.academyScene	  = variant >= 2;
		settings.jk2Campaign	  = variant == 0;
		settings.entities		  = &entities;
		settings.volumeCues		  = &cues;
		testFile_t	output;
		mapReport_t report;
		Check( WriteMap( bsp, 0, output, settings, report ), "lightning volume conversion" );
		output.bytes.Append( 0 );
		const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		if ( variant != 3 ) {
			Check( !strstr( map, "world_lightning" ) && !strstr( map, "lightningfx" ) && !strstr( map, "fx_strike" ) &&
					   !strstr( map, "fx_impact" ),
				   "lightning trigger escaped Academy MP" );
			continue;
		}
		const char *missing = strstr( map, "\"name\" \"q3_trigger_1\"" );
		const char *bound	= strstr( map, "\"name\" \"q3_trigger_2\"" );
		Check( SwitchKey( missing, "\"lightningfx\" \"custom/missing\"" ) &&
				   SwitchKey( missing, "\"source_targetname\" \"unbound\"" ) &&
				   SwitchKey( missing, "\"dmg\" \"40\"" ) && !SwitchKey( missing, "\"fx_strike\"" ) &&
				   !SwitchKey( missing, "\"fx_impact\"" ),
			   "missing lightning graph changed gameplay or borrowed another trigger's effects" );
		Check( SwitchKey( bound, "\"lightningfx\" \"env/huge_lightning\"" ) &&
				   SwitchKey( bound, "\"spawnflags\" \"1\"" ) &&
				   SwitchKey( bound, "\"source_targetname\" \"storm\"" ) &&
				   SwitchKey( bound, "\"fx_strike\" \"effects/jk3/fixture_strike\"" ) &&
				   SwitchKey( bound, "\"fx_impact\" \"effects/jk3/fixture_impact\"" ),
			   "bound lightning strike lost authored identity, start-off state or effect pair" );
	}
}

static void TestSilentSpeaker( fixture_t fixture ) {
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname target_speaker noise *confuse4 targetname alert spawnflags 4 usescript test/alert }\n"
		"{ classname target_speaker noise *confuse1 targetname voiced spawnflags 4 }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t bsp;
	entityView_t entities;
	char noise[ 64 ];
	if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) || !entities.Open( bsp ) ||
		 !entities.CopyAssetPath( 1, "noise", noise, sizeof( noise ) ) ) {
		Check( false, "invalid silent speaker fixture" );
		return;
	}
	mapVolumeCue_t cue = { };
	Check( !BindSpeakerVoice( "*confuse1.wav", false, 1, cue ) &&
			   !BindSpeakerVoice( "sound/test.wav", true, 1, cue ) &&
			   BindSpeakerVoice( "*death3", true, 1, cue ) && !strcmp( cue.shader, "snd_death3" ) &&
			   BindSpeakerVoice( noise, true, 1, cue ) && !cue.shader[ 0 ],
		   "unavailable Academy voice retained a different sample" );
	idList<mapVolumeCue_t> cues;
	cues.Append( cue );
	// Only the first three confusion events exist in the Academy combat bank.
	Check( entities.CopyAssetPath( 2, "noise", noise, sizeof( noise ) ) && BindSpeakerVoice( noise, true, 2, cue ) &&
			   !strcmp( cue.shader, "npc_snd_confuse1" ),
		   "Academy combat voice was not bound exclusively to an NPC" );
	cues.Append( cue );
	mapScriptRunner_t runner = { };
	runner.sourceEntity = 1;
	runner.worldTarget = true;
	runner.relayCallback = true;
	mapSettings_t settings;
	settings.multiplayerArena = true;
	settings.academyScene = true;
	settings.entities = &entities;
	settings.volumeCues = &cues;
	settings.scriptRunners = &runner;
	settings.scriptRunnerCount = 1;
	testFile_t output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "silent Academy MP speaker conversion" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *speaker = strstr( map, "\"name\" \"q3_noise_1\"" );
	Check( SwitchKey( speaker, "\"source_targetname\" \"alert\"" ) && SwitchKey( speaker, "\"spawnflags\" \"12\"" ) &&
			   SwitchKey( speaker, "\"function\" \"jk3::icarus_runner_1\"" ) &&
			   SwitchKey( speaker, "\"speaker_voice\" \"\"" ) && !SwitchKey( speaker, "\"snd_noise\"" ),
		   "missing Academy NPC voice discarded the speaker use callback or supplied a substitute sound" );
	const char *voiced = strstr( map, "\"name\" \"q3_noise_2\"" );
	Check( SwitchKey( voiced, "\"source_targetname\" \"voiced\"" ) && SwitchKey( voiced, "\"spawnflags\" \"12\"" ) &&
			   SwitchKey( voiced, "\"speaker_voice\" \"npc_snd_confuse1\"" ) && !SwitchKey( voiced, "\"snd_noise\"" ),
		   "Academy NPC voice lost the actor-relative combat alias" );
}

static void TestRunnerCurves( ) {
	Check( !*RunnerMotionDomain( false, false ) &&
			   !strcmp( RunnerMotionDomain( true, false ), "ravenWorldVelocity " ) &&
			   !strcmp( RunnerMotionDomain( false, true ), "ravenWorldAccel " ) &&
			   !strcmp( RunnerMotionDomain( true, true ), "ravenWorldMotion " ),
		   "independent Raven velocity and acceleration frames" );
	char text[ 96 ];
	const float start[] = { 4, 5 };
	const float end[] = { 12, 12 };
	runnerCurve_t size;
	size.Write( text, false, end, end );
	Check( !text[ 0 ], "leave fixed sprites unchanged" );
	size.Write( text, false, start, start );
	Check( !strcmp( text, "ravenSizeCurve 0 0 0\n" ), "hold one random size sample without interpolation" );
	size.Write( text, false, start, end );
	Check( !strcmp( text, "ravenSizeCurve 0 0 0\n" ), "ignore unflagged fire endpoint" );
	size.AddFlag( "Linear" );
	size.Write( text, false, start, end );
	Check( !text[ 0 ], "use native linear sprite motion" );
	size.AddFlag( "clamp" );
	size.parm[ 0 ] = 20;
	size.parm[ 1 ] = 10;
	size.Write( text, false, start, end );
	Check( !strcmp( text, "ravenSizeCurve 5 10 20\n" ), "storm blast size clamp and reversed range" );
	const float	  blue[]		 = { 0, 0, 1, 0, 0, 1 };
	const float	  variableBlue[] = { 0, 0, 1, 0, 0, 0.5f };
	runnerCurve_t rgb;
	rgb.WriteRGB( text, blue, blue );
	Check( !text[ 0 ], "leave fixed color untouched" );
	rgb.WriteRGB( text, blue, variableBlue );
	Check( !strcmp( text, "ravenRGBCurve 0 0 0\n" ), "unflagged tint holds starting blue" );
	rgb.AddFlag( "clamp" );
	rgb.parm[ 0 ] = rgb.parm[ 1 ] = 20;
	rgb.WriteRGB( text, variableBlue, blue );
	Check( !strcmp( text, "ravenRGBCurve 4 20 20\n" ), "jet exhaust reaches its end color at twenty percent" );
	rgb.WriteRGB( text, variableBlue, blue, true );
	Check( !strcmp( text, "ravenRGBCurve 36 20 20\n" ), "Academy arena saturates tint before additive fade" );
	runnerCurve_t alpha;
	alpha.AddFlag( "nonlinear" );
	alpha.parm[ 0 ] = 50;
	alpha.parm[ 1 ] = 60;
	alpha.Write( text, true, start, end );
	Check( !strcmp( text, "ravenAlphaCurve 2 50 60\n" ), "storm spark alpha" );
	runnerCurve_t steam = alpha;
	steam.AddFlag( "linear" );
	steam.Write( text, true, start, end );
	Check( !strcmp( text, "ravenAlphaCurve 3 50 60\n" ), "storm steam alpha" );
	alpha.AddFlag( "random" );
	alpha.Write( text, true, start, end );
	Check( !strcmp( text, "ravenAlphaCurve 18 50 60\n" ), "storm randomized spark alpha" );
	runnerCurve_t wave;
	wave.AddFlag( "wave" );
	wave.parm[ 0 ] = 2;
	wave.parm[ 1 ] = 5;
	wave.Write( text, true, start, end );
	Check( !strcmp( text, "ravenAlphaCurve 8 2 5\n" ), "fire wave frequency in source units" );
	wave.AddFlag( "linear" );
	wave.parm[ 0 ] = -0.5f;
	wave.Write( text, false, start, end );
	Check( !strcmp( text, "ravenSizeCurve 9 -0.5 5\n" ), "linear motion with signed wave" );
	wave.AddFlag( "nonlinear" );
	Check( wave.flags == 5, "Raven parameter modes share two bits" );
}

// Model 1 is the 16-unit hull, model 2 the 48-unit hull. A single
// target marker can serve multiple independently linked receivers.
static void TestMapVolumes( fixture_t &fixture ) {
	char		rotation[ 96 ];
	const float fire[]	= { -4, 4 };
	const float dust[]	= { 3, -3 };
	const float fixed[] = { -0.5f, -0.5f };
	const float still[] = { 0, 0 };
	for ( int title = 0; title < 2; ++title ) {
		RunnerRotationText( rotation, fire, title != 0, false );
		Check( !strcmp( rotation, "ravenRotationDelta -4 4 0\nravenRotationNear 16\n" ), "campaign fire spin" );
	}
	RunnerRotationText( rotation, fixed, false, true );
	Check( !strcmp( rotation, "ravenRotationDelta -0.5 -0.5 0\nravenRotationNear 12\n" ), "Outcast arena spin" );
	RunnerRotationText( rotation, dust, true, true );
	Check( !strcmp( rotation, "ravenRotationDelta -3 3 1\nravenRotationNear 4\n" ), "Academy arena spin decay" );
	RunnerRotationText( rotation, still, true, true );
	Check( !rotation[ 0 ], "leave static sprites unchanged" );
	TestRunnerCurves( );
	TestSilentSpeaker( fixture );
	TestLightningVolumes( fixture );
	TestStaticModelPose( fixture );
	TestFighterTrain( fixture );
	TestBreakableChunks( fixture );
	TestSiegeHealing( fixture );
	TestAsteroidField( fixture );
	const char source[] =
		"{ classname worldspawn music music/test.mp3 distancecull 1025.75 fogstart 348.25 linFogStart 175.5 radarrange "
		"4100.5 "
		"breath 3 clearstats 0 ls_12r az ls_12g za "
		"ls_12b mm ls_0r az "
		"ls_32r za }\n"
		"{ classname trigger_hurt model *1 targetname c_hurt wait 1 dmg 3 }\n"
		"{ classname trigger_hurt model *2 targetname gen_hurt spawnflags 2 wait 0.5 dmg 25 }\n"
		"{ classname trigger_hurt model *1 targetname ww_death spawnflags 9 dmg 10000 }\n"
		"{ classname trigger_hurt model *2 targetname ww_death spawnflags 9 dmg 10000 }\n"
		"{ classname trigger_hurt model *1 spawnflags 160 targetname drop dmg -1 count 250 delay 2 NPC_targetname trap "
		"}\n"
		"{ classname trigger_push model *1 spawnflags 384 target jump speed 925 wait -1 }\n"
		"{ classname target_push origin \"16 32 48\" angle -1 speed 1000 spawnflags 1 target jump }\n"
		"{ classname target_position origin \"32 64 128\" targetname jump angle 95 }\n"
		"{ classname trigger_teleport model *2 spawnflags 7 target exit }\n"
		"{ classname target_teleporter target exit targetname warp origin \"123 0 0\" }\n"
		"{ classname misc_teleporter_dest targetname exit origin \"80 90 100\" angles \"10 20 30\" }\n"
		"{ classname target_gravity_change gravity 240.5 spawnflags 1 targetname float }\n"
		"{ classname target_friction_change health 5 friction 4 targetname slide }\n"
		"{ classname target_friction_change friction 3 health 2 targetname slip }\n"
		"{ classname trigger_space model *1 }\n"
		"{ classname trigger_lightningstrike model *2 wait 275 random 125 lightningfx env/strike dmg 75 radius 65 }\n"
		"{ classname info_null targetname tempAim }\n"
		"{ classname func_group targetname lightAim spawnflags 1 }\n"
		"{ classname info_notnull script_targetname scriptAim targetname northAim origin \"24 25 26\" }\n"
		"{ classname target_position targetname permanentAim origin \"41 42 43\" }\n"
		"{ classname info_camp targetname campAim }\n"
		"{ classname target_location message Elevator count 9 origin \"105 200 300\" }\n"
		"{ classname target_location targetname west message Courtyard origin \"-105 200 300\" }\n"
		"{ classname target_location message @siege_dese_loc_1 }\n"
		"{ classname waypoint origin \"4 5 6\" targetname start target last targetJump upper spawnflags 2 }\n"
		"{ classname waypoint_small targetname last angle 170 }\n"
		"{ classname target_screenshake targetname quake intensity 1.5 duration 413 globalshake 0 }\n"
		"{ classname target_speaker noise \"sound\\vehicles\\shuttle\\flyby.mp3\" targetname birds wait 8 random 10 "
		"spawnflags 2 }\n"
		"{ classname target_speaker soundSet birds }\n"
		"{ classname target_speaker sounds 2 paintarget sound/call%d.wav }\n"
		"{ classname target_play_music music kor_lite targetname music1 }\n"
		"{ classname target_speaker noise *death3.wav spawnflags 4 }\n"
		"{ classname target_laser angle 37 dmg 27 target eye targetname aim spawnflags 1 }\n"
		"{ classname misc_camera targetname eye origin \"18 19 20\" angles \"10 20 30\" target fixed "
		"target2 camera1 target3 entered target4 left closetarget destroyed spawnflags 1 }\n"
		"{ classname fx_target_beam target eye dmg 100 duration -1 spawnflags 16 }\n"
		"{ classname fx_target_beam target fixed damage 25 wait 3 random 1 }\n"
		"{ classname info_null targetname fixed origin \"20 21 22\" }\n"
		"{ classname fx_explosion_trail targetname blaze target fixed soundSet fireburst radius 64 splashDamage 27 }\n"
		"{ classname fx_explosion_trail soundSet unnamed }\n"
		"{ classname light targetname hangarLamp origin \"120 220 320\" style 32 switch_style 12 style_off 9 "
		"spawnflags 4 }\n"
		"{ classname light origin \"124 224 324\" style 33 switch_style 11 style_off 7 }\n"
		"{ classname misc_dlight targetname movingLamp ownername cargoLift origin \"20 30 40\" spawnflags 1 count 34 "
		"bounceCount 10 style 54 switch_style 6 }\n"
		"{ classname light origin \"125 220 310\" style 12 light 600 }\n"
		"{ classname light origin \"130 225 330\" style 12 light 300 }\n"
		"{ classname misc_laser_arm origin \"10 20 30\" count 3 dmg 12 }\n"
		"{ classname misc_ion_cannon origin \"14 15 16\" target2 electric wait 5150 spawnflags 260 }\n"
		"{ classname misc_model_welder origin \"5 6 7\" angle 90 script_targetname weld }\n"
		"{ classname misc_spotlight origin \"8 6 4\" target spot1 target2 alarm spawnflags 1 }\n"
		"{ classname misc_spotlight origin \"8 7 4\" target camera1 }\n"
		"{ classname misc_camera origin \"8 6 2\" targetname camera1 target northAim wait 0.75 }\n"
		"{ classname misc_model_beacon origin \"4 4 4\" targetname beacon6 forcevisible 1 }\n"
		"{ classname fx_snow }\n"
		"{ classname fx_rain }\n"
		"{ classname fx_rain count 0 spawnflags 4 flashdelay 3000 }\n"
		"{ classname fx_wind angle 90 spawnflags 2 }\n"
		"{ classname fx_spacedust count 123 }\n"
		"{ classname fx_cloudlayer origin \"2 4 6\" radius 3000 }\n"
		"{ classname misc_weather_zone model *1 }\n"
		"{ classname fx_wind_zone model *2 angles \"5 10 15\" speed 0 origin \"8 16 24\" }\n"
		"{ classname fx_puff whichsystem 1 sabersparks 1 blowing \"low 3\" blowing \"duration 5\" }\n"
		"{ classname point_combat targetname perch target2 scout target4 last spawnflags 16 origin \"1 4 7\" }\n"
		"{ classname waypoint_navgoal targetname scout target perch target3 start targetJump cliff }\n"
		"{ classname target_relay targetname switchPanel targetShaderName models/props/panel "
		"targetShaderNewName models/props/on }\n"
		"{ classname target_relay targetname tint targetShaderName textures/wall targetShaderNewName textures/wall2 }\n"
		"{ classname misc_model_ghoul model models/map_objects/cinematics/comlink.glm origin \"4 8 10\" "
		"mins \"-2 -3 -4\" angles \"10 20 30\" targetname display script_targetname displayActor spawnflags 256 "
		"modelscale 5 modelscale_vec \"2 3 4\" }\n"
		"{ classname misc_model_ghoul model models/map_objects/cinematics/crystal.glm origin \"1 2 3\" modelscale 2 }\n"
		"{ classname misc_model_ghoul model models/map_objects/cinematics/comlink.glm origin \"4 5 6\" modelscale 0 }\n"
		"{ classname misc_model_breakable model models/map_objects/ships/tie_fighter.md3 origin \"8 0 64\" "
		"script_targetname tie1 }\n"
		"{ classname misc_model_breakable model models/map_objects/ships/tie_fighter.md3 origin \"4 0 64\" "
		"script_targetname wave1_tie1 health 120 spawnflags 4096 splashDamage 60 splashRadius 170 }\n"
		"{ classname misc_model_breakable model models/map_objects/ships/tie_bomber.md3 origin \"0 0 64\" "
		"script_targetname tie2 }\n"
		"{ classname misc_model_breakable model models/map_objects/ships/x_wing.md3 origin \"2 1 4\" "
		"script_targetname x_wing2 }\n"
		"{ classname misc_model_static model models/map_objects/ships/tie_fighter.md3 origin \"0 4 64\" }\n"
		"{ classname func_train model *1 model2 models/map_objects/ships/tie_fighter.md3 }\n"
		"{ classname misc_portal_camera origin \"1 2 3\" angle -2 targetname tunnel roll 30 spawnflags 2 }\n"
		"{ classname misc_portal_surface origin \"1 4 5\" target tunnel wait 3 }\n"
		"{ classname misc_portal_surface origin \"1 6 8\" }\n"
		"{ classname fx_runner origin \"3 5 7\" fxFile env/small_fire FXFILE env/final targetname torch target tunnel "
		"target2 alarm "
		"angles \"15 30 45\" fxTarget camera1 spawnflags 4 delay 80 random 15 splashDamage 7 splashRadius 18 soundSet "
		"yavintorch_lp }\n"
		"{ classname misc_skyportal origin \"4 9 2\" onlyfoghere 1 }\n"
		"{ classname trigger_hyperspace model *1 target jump target2 northAim }\n"
		"{ classname trigger_shipboundary model *2 target permanentAim traveltime 1350 }\n"
		"{ classname misc_skyportal_orient origin \"12 -5 16\" modelscale 0.125 }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid trigger volumes" );
	const int sceneryEnd = entities.Count( ) - 3; // Two flight volumes and the sky orientation marker follow.
	char noisePath[ 512 ];
	Check( entities.CopyAssetPath( 28, "noise", noisePath, sizeof( noisePath ) ) &&
			   !strcmp( noisePath, "sound/vehicles/shuttle/flyby.mp3" ),
		   "CTF4 shuttle asset key" );
	for ( int variant = 0; variant < 4; ++variant ) {
		const bool		  mp	   = ( variant & 1 ) != 0;
		const bool		  academy  = variant >= 2;
		mapScriptRunner_t receivers[ 6 ] = { };
		receivers[ 0 ].sourceEntity		 = 7;
		receivers[ 0 ].worldTarget		 = true;
		receivers[ 0 ].relayCallback	 = true;
		mapScriptRunner_t &secret		 = receivers[ 1 ];
		secret.secret					 = true;
		secret.sourceEntity				 = 33;
		secret.count					 = academy ? 0 : 2;
		secret.excludedSkills			 = 4;
		memcpy( secret.targetName, "cache", sizeof( "cache" ) );
		memcpy( secret.triggerSound, "sound/secret", sizeof( "sound/secret" ) );
		mapSettings_t settings;
		settings.assetNamespace	   = academy ? "jk3" : "jk2";
		settings.campaignModelStem = "fixture";
		idList<mapPortal_t> portals;
		mapPortal_t			remote;
		remote.shader	   = 17;
		remote.entity	   = sceneryEnd - 4;
		remote.normal[ 1 ] = 1;
		remote.distance	   = 4;
		portals.Append( remote );
		settings.portals		   = &portals;
		settings.weatherMedia[ WEATHER_RAIN ]			= "textures/fixture/rain";
		settings.weatherMedia[ WEATHER_HAZE ]			= "fixture/haze";
		settings.weatherMedia[ WEATHER_HAZE2 ]			= "fixture/haze2";
		settings.weatherMedia[ WEATHER_LIGHTNING ]		= "effects/fixture/strike";
		settings.weatherMedia[ WEATHER_IMPACT ]			= "effects/fixture/impact";
		settings.weatherMedia[ WEATHER_THUNDER_CLOSE2 ] = "sound/fixture/close2";
		settings.weatherMedia[ WEATHER_SABER_FIZZ ]		= "effects/fixture/saber_fizz";
		settings.weatherMedia[ WEATHER_ACID_FIZZ ]		= "effects/fixture/acid_fizz";
		settings.weatherMedia[ WEATHER_BREATH ]			= "effects/fixture/breath";
		settings.weatherMedia[ WEATHER_WATERBREATH ]	= "effects/fixture/waterbreath";
		mapFog_t fogs[ 3 ]								= { };
		for ( int i = 0; i < 3; ++i ) {
			fogs[ i ].sourceFog = i + 1;
			fogs[ i ].global	= i != 2;
			fogs[ i ].depth		= 80;
			for ( int axis = 0; axis < 3; ++axis ) {
				fogs[ i ].radius[ axis ]	   = 64;
				fogs[ i ].rotation[ axis * 4 ] = 1;
			}
		}
		settings.fogs			   = fogs;
		settings.fogCount		   = 3;
		const int		   tint	   = sceneryEnd - 15;
		const int		   panel   = tint - 1;
		idList<mapRemap_t> remaps;
		mapRemap_t		   row = { };
		// This material occurs only on converted models, with no preceding
		// brush alias. Its two distinct native skins share the same source.
		char panelSource[ 64 ];
		char panelDestination[ 64 ];
		Check(
			HasShaderRemap( entities, panel ) &&
				entities.CopyAssetPath( panel, "targetShaderName", panelSource, sizeof( panelSource ) ) &&
				entities.CopyAssetPath( panel, "targetShaderNewName", panelDestination, sizeof( panelDestination ) ) &&
				BeginRemap( row, panel, panelSource, panelDestination, "native/panel_on" ) &&
				SameRemapShader( "models/props.v1/panel.tga", "models/props.v1/panel" ) &&
				!SameRemapShader( "models/props.v1/panel", "models/props.v1/other" ) &&
				BindModelRemap( row, "models/props/panel2", "native/other" ) && !row.bound &&
				BindModelRemap( row, "MODELS/PROPS/PANEL.TGA", "native/skin1" ) && row.bound &&
				BindModelRemap( row, "models/props/panel.jpg", "NATIVE/SKIN1" ) &&
				BindModelRemap( row, "models/props/panel.png", "native/skin2" ) &&
				!BindModelRemap( row, "models/props/panel", "invalid alias" ),
			"standalone model remap matching or alias validation failed" );
		remaps.Append( row );
		Check( HasShaderRemap( entities, tint ) && !HasShaderRemap( entities, tint + 1 ) &&
				   !BeginRemap( row, tint, "bad path", "textures/wall2", "native/dst" ) &&
				   BeginRemap( row, tint, "textures/wall", "textures/wall2", "native/dst" ) && !row.bound &&
				   AddRemapAlias( row, "native/brush" ) && AddRemapAlias( row, "NATIVE/BRUSH" ) &&
				   AddRemapAlias( row, "native/vertex" ) && !AddRemapAlias( row, "broken\"key" ) &&
				   BindModelRemap( row, "textures/wall.tga", "native/model" ),
			   "invalid material remap token or alias" );
		remaps.Append( row );
		settings.remaps			   = &remaps;
		settings.entities		   = &entities;
		settings.multiplayerArena = mp;
		settings.academyScene	  = academy;
		settings.jk2Campaign	  = !mp && !academy;
		idList<mapVolumeCue_t> cues;
		if ( mp ) {
			const mapVolumeCue_t jump  = { 7, "snd_push", "sound/test/jump" };
			const mapVolumeCue_t enter = { 9, "snd_telein", "sound/test/telein" };
			const mapVolumeCue_t exit  = { 10, "snd_teleout", "sound/test/teleout" };
			mapVolumeCue_t		 torch = { sceneryEnd - 2, "fx_runner", "effects/fixture/torch" };
			cues.Append( torch );
			// Outcast has one flame layer and two smoke choices. Academy
			// adds a second independent three-way flame selection.
			mapVolumeCue_t choices = { sceneryEnd - 2, "fx_choices", "6" };
			if ( academy ) {
				memcpy( choices.shader, "18", 3 );
			}
			cues.Append( choices );
			cues.Append( jump );
			cues.Append( enter );
			cues.Append( exit );
			settings.volumeCues = &cues;
		}
		settings.scriptRunners	   = receivers;
		settings.scriptRunnerCount = 2;
		if ( academy && mp ) {
			for ( int i = 1; i < entities.Count( ); ++i ) {
				const entityString_t *name = entities.Find( i, "targetname" );
				if ( name && entities.Equal( *name, "hangarLamp" ) ) {
					receivers[ 2 ].sourceEntity	 = i;
					receivers[ 2 ].worldTarget	 = true;
					receivers[ 2 ].relayCallback = true;
					settings.scriptRunnerCount	 = 3;
					break;
				}
			}
		}
		if ( academy && !mp ) {
			receivers[ 2 ].sourceEntity		= panel - 2;
			receivers[ 2 ].combatPoint		= true;
			receivers[ 2 ].combatPointFlags = 16;
			receivers[ 3 ].sourceEntity		= panel - 1;
			receivers[ 3 ].navGoalSize		= 16;
			memcpy( receivers[ 3 ].targetName, "scout", sizeof( "scout" ) );
			settings.scriptRunnerCount = 4;
		}
		// Supply both candidates even on Outcast to check that the writer
		// independently enforces the arena title and TOGGLE gate.
		if ( mp ) {
			for ( int i = 1; i <= 2; ++i ) {
				mapScriptRunner_t &volume = receivers[ settings.scriptRunnerCount++ ];
				volume.sourceEntity = i;
				volume.worldTarget = true;
				volume.relayCallback = true;
			}
		}
		// Spawn feedback is shared by the two arena transfer classes and
		// ordinary spawning. A campaign must ignore even supplied arena cues.
		const mapVolumeCue_t transfers[] = {
			{ 0, "fx_teleport_in", "effects/fixture/in" },		 { 0, "fx_teleport_out", "effects/fixture/out" },
			{ 0, "fx_teleport_shell", "effects/fixture/shell" }, { 0, "fx_teleport_light", "effects/fixture/light" },
			{ 0, "fx_teleport_bolt1", "effects/fixture/bolt1" }, { 0, "fx_teleport_bolt2", "effects/fixture/bolt2" },
			{ 0, "snd_teleport_in", "sound/fixture/enter" },	 { 0, "snd_teleport_out", "sound/fixture/leave" } };
		for ( const mapVolumeCue_t &cue : transfers ) {
			cues.Append( cue );
		}
		const mapVolumeCue_t level = { 0, "snd_level_music", "sound/fixture/score" };
		cues.Append( level );
		const mapVolumeCue_t bank = { 0, "ambient_default", "birds" };
		const mapVolumeCue_t loop = { 0, "ambient_birds_loop", "sound/fixture/birds" };
		cues.Append( bank );
		cues.Append( loop );
		const mapVolumeCue_t noise = { 28, "snd_noise", "sound/test" };
		cues.Append( noise );
		const char *alias = SpeakerVoice( "*death3.wav", academy );
		Check( alias && !strcmp( alias, "snd_death3" ) && !SpeakerVoice( "*death4.wav", academy ) &&
				   !SpeakerVoice( "*Death3.wav", academy ) && ( SpeakerVoice( "*jump1", academy ) != NULL ) == academy,
			   "custom speaker variant matching" );
		if ( mp ) {
			const char *const groups[] = { "anger", "victory", "taunt", "deflect", "gloat" };
			char			  token[ 64 ];
			char			  expected[ 64 ];
			for ( const char *group : groups ) {
				for ( int i = 1; i <= 3; ++i ) {
					snprintf( token, sizeof( token ), "*%s%d.wav", group, i );
					snprintf( expected, sizeof( expected ), "snd_duel_%s%d", group, i );
					const char *voice = SpeakerVoice( token, academy );
					Check( academy ? voice && !strcmp( voice, expected ) : !voice, "duel speaker token" );
				}
			}
			const char *const team[] = { "att_attack",	  "att_primary", "att_second",	 "def_guns",	"def_position",
										 "def_primary",	  "def_second",	 "reply_coming", "reply_go",	"reply_no",
										 "reply_stay",	  "reply_yes",	 "req_assist",	 "req_demo",	"req_hvy",
										 "req_medic",	  "req_sup",	 "req_tech",	 "spot_air",	"spot_defenses",
										 "spot_emplaced", "spot_sniper", "spot_troops",	 "tac_cover",	"tac_fallback",
										 "tac_follow",	  "tac_hold",	 "tac_split",	 "tac_together" };
			for ( int i = 0; i < 29; ++i ) {
				const char *leaf = TeamSpeakerToken( i );
				Check( leaf && !strcmp( leaf, team[ i ] ), "team speaker registration order" );
				snprintf( token, sizeof( token ), "*%s.mp3", team[ i ] );
				snprintf( expected, sizeof( expected ), "snd_team_%s", team[ i ] );
				const char *voice = SpeakerVoice( token, academy );
				Check( academy ? voice && !strcmp( voice, expected ) : !voice, "team speaker token" );
			}
			Check( !TeamSpeakerToken( -1 ) && !TeamSpeakerToken( 29 ) && !SpeakerVoice( "*taunt4.wav", academy ) &&
					   !SpeakerVoice( "*Att_attack.wav", academy ) && !SpeakerVoice( "*req_tech2.wav", academy ) &&
					   ( SpeakerVoice( "*taunt1", academy ) != NULL ) == academy &&
					   ( SpeakerVoice( "*req_medic.other.wav", academy ) != NULL ) == academy,
				   "speaker bounds, case or extension handling" );
		}
		if ( mp ) {
			mapVolumeCue_t voice = { 32, "speaker_voice", { } };
			memcpy( voice.shader, alias, strlen( alias ) + 1 );
			cues.Append( voice );
		}
		const mapVolumeCue_t profile = { 31, "music_dynamic", "sound/score" };
		cues.Append( profile );
		if ( !mp ) {
			const mapVolumeCue_t mid = { sceneryEnd - 2, "snd_mid", "sound/test/torch" };
			cues.Append( mid );
			const mapVolumeCue_t one = { 30, "snd_noise", "sound/call1" };
			const mapVolumeCue_t two = { 30, "snd_noise", "sound/call2" };
			cues.Append( one );
			cues.Append( two );
		}
		settings.objectImpactRoot = "fixture/objects";
		settings.volumeCues = &cues;
		retainedLightSet_t lights;
		Check( lights.Open( entities, uint64_t( bytes.Num( ) ) ), "styled source fixtures" );
		settings.retainedLights = &lights;
		idList<mapDirectMotion_t> flights;
		if ( !mp ) {
			flightClip_t track = { };
			track.milliseconds = 50;
			track.frameCount   = 2;
			for ( int i = academy ? 1 : 0; i < ( academy ? 3 : 1 ); ++i ) {
				mapDirectMotion_t &motion = flights.Alloc( );
				motion.sourceEntity		  = sceneryEnd - 11 + i;
				char name[ 80 ];
				snprintf( name, sizeof( name ), "tracks/flight_%d", motion.sourceEntity );
				track.name = name;
				motion.tracks.Append( track );
			}
			if ( !academy ) {
				mapDirectMotion_t &escort = flights.Alloc( );
				escort.sourceEntity		  = sceneryEnd - 8;
				track.name				  = "roff/yavin_east";
				escort.tracks.Append( track );
				track.name = "roff/yavin_west";
				escort.tracks.Append( track );
			}
			settings.directMotions = &flights;
		}
		testFile_t	output;
		mapReport_t report;
		Check( WriteMap( bsp, 0, output, settings, report ), "map volume conversion failed" );
		output.bytes.Append( 0 );
		const char *map		  = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		Check( ( strstr( map, "\"snd_object_hit\" \"sound/fixture/objects/hit\"" ) != NULL ) == !mp &&
				   ( strstr( map, "\"snd_object_break\"" ) != NULL ) == !mp && !strstr( map, "\"snd_object_hurt\"" ) &&
				   ( strstr( map, "\"snd_object_hit_heavy\"" ) != NULL ) == ( academy && !mp ) &&
				   ( strstr( map, "\"fx_kick_impact\" \"effects/jk3/melee/kick_impact\"" ) != NULL ) ==
					   ( academy && !mp ) &&
				   ( strstr( map, "\"fx_kick_impact_silent\" \"effects/jk3/melee/kick_impact_silent\"" ) != NULL ) ==
					   ( academy && !mp ),
			   "object impact bindings" );
		TestWeather( map, panel - 11, academy, mp );
		fixture_t marker = fixture;
		PutInt( marker.lumps[ LUMP_MODELS ].Ptr( ) + 36, 1 );
		PutInt( marker.lumps[ LUMP_SHADERS ].Ptr( ) + 68, academy ? raven::CONTENTS_INSIDE : raven::CONTENTS_OUTSIDE );
		idList<unsigned char> markerBytes = marker.Build( );
		bspView_t			  markerBsp;
		testFile_t			  markerFile;
		mapReport_t			  markerReport;
		Check( markerBsp.Open( markerBytes.Ptr( ), markerBytes.Num( ) ) &&
				   WriteMap( markerBsp, 0, markerFile, settings, markerReport ),
			   "weather marker export" );
		markerFile.bytes.Append( 0 );
		const char *markerMap = reinterpret_cast<const char *>( markerFile.bytes.Ptr( ) );
		const char *plane	  = academy ? "\"weatherBrush_0_0\" \"inside 1 0 0 16 -1 0 0 16"
										: "\"weatherBrush_0_0\" \"outside 1 0 0 16 -1 0 0 16";
		Check( ( strstr( markerMap, plane ) != NULL ) == ( academy || !mp ), "weather marker classification" );
		TestLightSwitches( map, academy, mp );
		for ( const mapVolumeCue_t &cue : transfers ) {
			char pair[ 384 ];
			snprintf( pair, sizeof( pair ), "\"%s\" \"%s\"", static_cast<const char *>( cue.key ), cue.shader );
			const char *first = strstr( map, pair );
			Check( SwitchKey( map, pair ) == mp && ( mp ? first && !strstr( first + 1, pair ) : !first ),
				   "Teleport media must bind once on arena worldspawn only" );
		}
		TestSecurityCameraMap( map, academy, mp );
		char mapping[ 160 ];
		snprintf( mapping, sizeof( mapping ),
				  "\"remap_%d\" \"textures/wall textures/wall2 native/dst native/brush native/vertex native/model\"",
				  tint );
		char relayKey[ 96 ];
		snprintf( relayKey, sizeof( relayKey ), "\"name\" \"q3_relay_%d\"\n\"q3_source_entity\" \"%d\"", tint, tint );
		const char *remapRelay = strstr( map, relayKey );
		Check( mp ? SwitchKey( map, mapping ) && SwitchKey( remapRelay, "\"source_targetname\" \"tint\"" ) &&
						!SwitchKey( remapRelay, "\"source_target\"" )
				  : !strstr( map, "\"remap_" ),
			   "arena remap-only relay lost its identity or material aliases" );
		snprintf( mapping, sizeof( mapping ),
				  "\"remap_%d\" \"models/props/panel models/props/on native/panel_on native/skin1 native/skin2\"",
				  panel );
		snprintf( relayKey, sizeof( relayKey ), "\"name\" \"q3_relay_%d\"\n\"q3_source_entity\" \"%d\"", panel, panel );
		Check( mp ? SwitchKey( map, mapping ) &&
						SwitchKey( strstr( map, relayKey ), "\"source_targetname\" \"switchPanel\"" )
				  : !strstr( map, "\"remap_" ),
			   "model-only remap did not preserve its relay, exact skin aliases and MP scope" );
		TestGhoulMap( map, sceneryEnd - 14, academy, mp );
		TestFlybyMap( map, sceneryEnd - 11, academy, mp );
		const char *runner = strstr( map, "\"classname\" \"arena_fx_runner\"" );
		Check( mp ? ( runner && SwitchKey( runner, "\"fxFile\" \"env/small_fire\"" ) &&
					  SwitchKey( runner, "\"fx_runner\" \"effects/fixture/torch\"" ) &&
					  SwitchKey( runner, academy ? "\"fx_choices\" \"18\"" : "\"fx_choices\" \"6\"" ) &&
					  SwitchKey( runner, "\"source_target2\" \"alarm\"" ) && SwitchKey( runner, "\"random\" \"15\"" ) &&
					  SwitchKey( runner, "\"splashDamage\" \"7\"" ) &&
					  SwitchKey( runner, academy ? "\"aim_origin\" \"1 2 3\"" : "\"aim_origin\" \"8 6 2\"" ) &&
					  SwitchKey( runner, "\"source_skyportal\"" ) == academy )
				  : !runner,
			   "MP runner lost variant aim, targets, timing, media, or sky visibility" );
		const char *campaign = strstr( map, "\"classname\" \"fx_runner\"" );
		Check( mp ? !campaign
				  : campaign && SwitchKey( campaign, "\"fxFile\" \"env/final\"" ) &&
						SwitchKey( campaign, "\"source_angles\" \"-90 0 0\"" ) &&
						SwitchKey( campaign, "\"aim_origin\" \"1 2 3\"" ) &&
						SwitchKey( campaign, "\"source_target2\" \"alarm\"" ) &&
						SwitchKey( campaign, "\"snd_mid\" \"sound/test/torch\"" ) &&
						SwitchKey( campaign, "\"delay\" \"80\"" ) && SwitchKey( campaign, "\"splashRadius\" \"18\"" ) &&
						!strstr( campaign + 1, "\"classname\" \"fx_runner\"" ),
			   "campaign runner lost scalar angle default, target, damage, delay or middle sound" );
		const char *camera	= strstr( map, "\"classname\" \"portal_camera\"" );
		const char *surface = strstr( map, "\"classname\" \"portal_surface\"" );
		Check( camera && SwitchKey( camera, "\"roll\" \"30\"" ) &&
				   SwitchKey( camera, "\"source_targetname\" \"tunnel\"" ) &&
				   SwitchKey( camera, "\"spawnflags\" \"2\"" ),
			   "portal camera lost angle metadata or name" );
		Check( surface && SwitchKey( surface, "\"source_target\" \"tunnel\"" ) &&
				   SwitchKey( surface, "\"wait\" \"3\"" ) &&
				   SwitchKey( surface, academy ? "models/jk3/fixture_portal_" : "models/jk2/fixture_portal_" ) &&
				   SwitchKey( surface, academy ? "textures/jk3/fixture_m17/material_mirror"
											   : "textures/jk2/fixture_m17/material_mirror" ) &&
				   !strstr( surface + 1, "\"classname\" \"portal_surface\"" ),
			   "targeted portal needs a dedicated model, mirror must remain on world" );
		const char *spot	   = strstr( map, "\"classname\" \"spotlight\"" );
		const char *secondSpot = spot ? strstr( spot + 1, "\"classname\" \"spotlight\"" ) : NULL;
		const char *beacon	   = strstr( map, "\"classname\" \"beacon\"" );
		Check( mp ? !spot
				  : spot && secondSpot && SwitchKey( spot, "\"source_target\" \"spot1\"" ) &&
						SwitchKey( spot, "\"source_target2\" \"alarm\"" ) &&
						SwitchKey( spot, "\"spawnflags\" \"1\"" ) && !SwitchKey( spot, "\"spot_aim\"" ) &&
						SwitchKey( secondSpot, "\"spot_aim\" \"8 6 2\"" ) &&
						SwitchKey( spot, academy ? "\"def_signal\" \"jk3_fixture_spotlight_binding\""
												 : "\"def_signal\" \"jk2_fixture_spotlight_binding\"" ),
			   "live and point searchlight bindings" );
		Check( academy && !mp ? beacon && SwitchKey( beacon, "\"source_targetname\" \"beacon6\"" ) &&
									SwitchKey( beacon, "\"forcevisible\" \"1\"" ) &&
									SwitchKey( beacon, "\"def_signal\" \"jk3_fixture_beacon_binding\"" )
							  : !beacon,
			   "Academy campaign beacon routing" );
		const char *arm	   = strstr( map, "\"classname\" \"laser_arm\"" );
		const char *ion	   = strstr( map, "\"classname\" \"ion_cannon\"" );
		const char *welder = strstr( map, "\"classname\" \"welder\"" );
		Check( mp ? !arm && !ion && !welder
				  : arm && ion && welder && SwitchKey( arm, "\"dmg\" \"12\"" ) &&
						SwitchKey( ion, "\"source_target2\" \"electric\"" ) && SwitchKey( ion, "\"wait\" \"5150\"" ) &&
						SwitchKey( ion, "\"not_easy\" \"1\"" ) &&
						SwitchKey( ion, academy ? "\"def_turret\" \"jk3_fixture_ion_cannon_binding\""
												: "\"def_turret\" \"jk2_fixture_ion_cannon_binding\"" ) &&
						SwitchKey( welder, "\"source_script_targetname\" \"weld\"" ) &&
						SwitchKey( welder, academy ? "\"def_welder\" \"jk3_fixture_welder_binding\""
												   : "\"def_welder\" \"jk2_fixture_welder_binding\"" ),
			   "campaign machinery routing and bindings" );
		const char *driver = strstr( map, "\"name\" \"q3_style_12\"" );
		const char *lamp   = strstr( map, "\"q3_light_base\" \"2 2 2\"" );
		Check( driver && !strstr( driver + 1, "\"name\" \"q3_style_12\"" ) && lamp &&
				   SwitchKey( lamp, "\"networkSync\" \"0\"" ) == mp,
			   "style driver duplicated or black first frame destroyed base intensity" );
		const char *voice	  = strstr( map, "\"name\" \"q3_noise_32\"" );
		Check( ( voice != NULL ) == mp && ( !voice || ( strstr( voice, "\"spawnflags\" \"12\"" ) &&
														strstr( voice, "\"speaker_voice\" \"snd_death3\"" ) ) ),
			   "custom speaker activates on owner" );
		const char *area = strstr( map, "\"name\" \"q3_secret_33\"" );
		Check( ( area != NULL ) == !mp &&
				   ( !area ||
					 ( strstr( area, academy ? "\"total_secrets\" \"0\"" : "\"total_secrets\" \"2\"" ) &&
					   strstr( area, "\"source_targetname\" \"cache\"" ) &&
					   strstr( area, "\"snd_secret\" \"sound/secret\"" ) && strstr( area, "\"not_hard\" \"1\"" ) ) ) &&
				   ( strstr( map, "\"clearstats\" \"0\"" ) != NULL ) == ( academy && !mp ),
			   "campaign secret export" );
		const char *music	  = strstr( map, "\"name\" \"q3_music_31\"" );
		Check(
			( music != NULL ) == ( !mp || academy ) &&
				( !music || ( strstr( music, "\"music_dynamic\" \"1\"" ) && strstr( music, "\"music\" \"kor_lite\"" ) &&
							  strstr( music, "\"s_shader\" \"sound/score\"" ) ) ),
			"music profile variant binding" );
		const char *speaker	  = strstr( map, "\"name\" \"q3_noise_28\"" );
		Check( speaker && strstr( speaker, "\"snd_noise\" \"sound/test\"" ) &&
				   strstr( speaker, "\"source_targetname\" \"birds\"" ) && strstr( speaker, "\"random\" \"10\"" ) &&
				   !strstr( map, "q3_noise_29" ) && ( strstr( map, "\"snd_noise2\" \"sound/call2\"" ) != NULL ) == !mp,
			   "ambient and direct speaker routing" );
		const char *shake	  = strstr( map, "\"classname\" \"arena_screenshake\"" );
		Check( ( shake != NULL ) == ( mp && academy ) &&
				   ( !shake ||
					 ( strstr( shake, "\"source_targetname\" \"quake\"" ) && strstr( shake, "\"intensity\" \"1.5\"" ) &&
					   strstr( shake, "\"duration\" \"413\"" ) && strstr( shake, "\"globalshake\" \"0\"" ) ) ),
			   "Academy arena shake dispatch" );
		const char *coolant	  = strstr( map, "\"source_targetname\" \"c_hurt\"" );
		const char *generator = strstr( map, "\"source_targetname\" \"gen_hurt\"" );
		const char *first	  = strstr( map, "\"source_targetname\" \"ww_death\"" );
		const char *second	  = first ? strstr( first + 1, "\"source_targetname\" \"ww_death\"" ) : NULL;
		Check( !SwitchKey( coolant, "\"function\"" ) &&
				SwitchKey( generator, "\"function\" \"jk3::icarus_runner_2\"" ) == ( academy && mp ) &&
				( !mp || academy || !SwitchKey( generator, "\"function\"" ) ),
			   "hurt use must bind only the Academy MP toggle callback in this fixture" );
		Check( coolant && generator && first && second && coolant < generator && generator < first &&
				   strstr( coolant, "\"wait\" \"1\"\n\"dmg\" \"3\"" ) &&
				   strstr( generator, "\"wait\" \"0.5\"\n\"dmg\" \"25\"" ) && strstr( map, "\"spawnflags\" \"2\"" ) &&
				   strstr( map, "\"spawnflags\" \"9\"" ) && strstr( first, "\"dmg\" \"10000\"" ) &&
				   strstr( second, "\"dmg\" \"10000\"" ) && strstr( first, "( 1 0 0 -16 )" ) &&
				   strstr( first, "( 1 0 0 -16 )" ) < second && strstr( second, "( 1 0 0 -48 )" ) &&
				   strstr( second, "textures/common/trigmulti" ),
			   "coolant, generator or walkway hazard lost brush, damage, wait or flags" );
		Check( ( strstr( map, "tempAim" ) != NULL ) == !mp &&
				   ( strstr( map, "lightAim" ) != NULL ) == ( !mp && !academy ) &&
				   ( strstr( map, "campAim" ) != NULL ) == mp && strstr( map, "scriptAim" ) &&
				   strstr( map, "permanentAim" ) && strstr( map, "\"origin\" \"41 42 43\"" ),
			   "marker lifetime, camp scope or unreferenced position lost" );
		const char *elevator  = strstr( map, "\"message\" \"Elevator\"" );
		const char *courtyard = strstr( map, "\"message\" \"Courtyard\"" );
		Check( mp ? elevator && courtyard && elevator < courtyard && strstr( elevator, "\"count\" \"9\"" ) &&
						strstr( courtyard, "\"source_targetname\" \"west\"" ) &&
						!strstr( courtyard + 1, "\"message\" \"Courtyard\"" )
				  : !elevator && !courtyard,
			   "team location order, mode or target alias lost" );
		Check( ( strstr( map, "#str_91150046" ) != NULL ) == ( mp && academy ) &&
				   ( strstr( map, "@siege_dese_loc_1" ) != NULL ) == ( mp && !academy ),
			   "team location language binding" );
		const char *perch = strstr( map, "\"waypoint_name\" \"perch\"" );
		const char *scout = strstr( map, "\"waypoint_name\" \"scout\"" );
		Check( ( perch != NULL ) == ( academy && !mp ) && ( scout != NULL ) == ( academy && !mp ) &&
				   !strstr( map, "\"source_targetname\" \"perch\"" ) &&
				   !strstr( map, "\"source_targetname\" \"scout\"" ) &&
				   ( !perch || ( SwitchKey( perch, "\"source_target2\" \"scout\"" ) &&
								 SwitchKey( perch, "\"source_target4\" \"last\"" ) ) ) &&
				   ( !scout || ( SwitchKey( scout, "\"source_target\" \"perch\"" ) &&
								 SwitchKey( scout, "\"source_target3\" \"start\"" ) &&
								 SwitchKey( scout, "\"source_targetJump\" \"cliff\"" ) ) ),
			   "Academy campaign graph edges lost or exposed as Use targets" );
		const bool nodes = !mp || academy;
		Check( ( strstr( map, "\"source_class\" \"waypoint\"" ) != NULL ) == nodes &&
				   ( strstr( map, "\"source_class\" \"waypoint_small\"" ) != NULL ) == nodes &&
				   ( strstr( map, "\"source_targetJump\" \"upper\"" ) != NULL ) == nodes &&
				   ( strstr( map, "\"source_angles\" \"0 170 0\"" ) != NULL ) == nodes,
			   "NPC edge or waypoint import crossed variant dispatch" );
		Check( strstr( map, "\"classname\" \"target_laser\"" ) && strstr( map, "\"source_target\" \"eye\"" ) &&
				   strstr( map, "\"dmg\" \"27\"" ) && strstr( map, "\"source_angles\" \"0 37 0\"" ) &&
				   ( strstr( map, "\"laser_aim\" \"18 19 20\"" ) != NULL ) == !mp,
			   "laser angle, damage or campaign camera destination lost" );
		Check( ( strstr( map, "\"classname\" \"target_beam\"" ) != NULL ) == !mp &&
				   ( strstr( map, "\"beam_endpoint\" \"20 21 22\"" ) != NULL ) == !mp &&
				   ( strstr( map, "\"damage\" \"25\"" ) != NULL ) == !mp && !strstr( map, "\"damage\" \"100\"" ) &&
				   ( strstr( map, "\"speed\" \"-1\"" ) != NULL ) == !mp,
			   "campaign beam endpoint, duration or explicit damage changed" );
		Check( ( strstr( map, "\"classname\" \"explosion_trail\"" ) != NULL ) == !mp &&
				   ( strstr( map, "\"trail_aim\" \"20 21 22\"" ) != NULL ) == !mp &&
				   ( strstr( map, "\"source_soundset\" \"fireburst\"" ) != NULL ) == !mp &&
				   !strstr( map, "\"source_soundset\" \"unnamed\"" ) &&
				   ( strstr( map, "\"splashDamage\" \"27\"" ) != NULL ) == !mp,
			   "campaign trail lost its aim, eligibility or separate impact damage" );
		const char *jump = strstr( map, "\"name\" \"q3_destination_8\"" );
		Check( strstr( map, "\"classname\" \"world_push\"" ) && strstr( map, "\"classname\" \"target_push\"" ) &&
				   strstr( map, "\"source_angles\" \"0 -1 0\"" ) && strstr( map, "\"wait\" \"-1\"" ) &&
				   strstr( map, "\"speed\" \"925\"" ) && jump && !strstr( jump + 1, "\"name\" \"q3_destination_8\"" ) &&
				   strstr( map, "\"classname\" \"world_teleport\"" ) &&
				   strstr( map, "\"source_classname\" \"target_teleporter\"" ) &&
				   strstr( map, "\"origin\" \"80 90 100\"" ) && strstr( map, "\"source_angles\" \"10 20 30\"" ),
			   "jump or teleport source, marker sharing or native destination changed" );
		Check( strstr( map, "\"classname\" \"world_hurt\"" ) && strstr( map, "\"npc_targetname\" \"trap\"" ) &&
				   strstr( map, "\"count\" \"250\"" ) && strstr( map, "\"delay\" \"2\"" ) &&
				   ( strstr( map, "\"falling_to_death\" \"1\"" ) != NULL ) == mp &&
				   ( strstr( map, "\"classname\" \"world_flight\"" ) != NULL ) == ( academy && mp ) &&
				   ( strstr( map, "\"source_target2\" \"northAim\"" ) != NULL ) == ( academy && mp ) &&
				   ( strstr( map, "\"traveltime\" \"1350\"" ) != NULL ) == ( academy && mp ) &&
				   ( strstr( map, "\"classname\" \"world_space\"" ) != NULL ) == ( academy && mp ) &&
				   ( strstr( map, "\"classname\" \"world_lightning\"" ) != NULL ) == ( academy && mp ) &&
				   ( strstr( map, "\"wait\" \"275\"" ) != NULL ) == ( academy && mp ),
			   "environmental trigger leaked across variants or lost its raw timing" );
		if ( mp ) {
			Check( !strstr( map, "target_gravity_change" ) && !strstr( map, "target_friction_change" ) &&
					   strstr( map, "\"snd_push\" \"sound/test/jump\"" ) &&
					   strstr( map, "\"snd_telein\" \"sound/test/telein\"" ) &&
					   strstr( map, "\"snd_teleout\" \"sound/test/teleout\"" ),
				   "invalid MP target or sound binding" );
		} else {
			Check( strstr( map, "\"function\" \"" ) && strstr( map, "icarus_runner_7" ) &&
					   strstr( map, "\"spawn_excluded_skills\" \"1\"" ) && strstr( map, "\"inactive\" \"1\"" ) &&
					   strstr( map, "\"gravity\" \"240.5\"" ) && strstr( map, "\"source_spawnflags\" \"1\"" ) &&
					   strstr( map, "\"friction\" \"4\"" ) && strstr( map, "\"friction\" \"2\"" ),
				   "SP alias, eligibility or callback lost" );
		}
	}
	const char *const invalid[] = { "{ classname worldspawn }\n{ classname trigger_push model *0 }",
									"{ classname worldspawn }\n{ classname trigger_hurt model *3 }",
									"{ classname worldspawn }\n{ classname trigger_teleport model *1bad }",
									"{ classname worldspawn }\n{ classname trigger_lightningstrike model *1 }" };
	for ( const char *entry : invalid ) {
		const int length = int( strlen( entry ) ) + 1;
		memcpy( fixture.Allocate( LUMP_ENTITIES, length ), entry, length );
		bytes = fixture.Build( );
		bspView_t	 bad;
		entityView_t table;
		Check( bad.Open( bytes.Ptr( ), bytes.Num( ) ) && table.Open( bad ), "bad trigger fixture failed early" );
		mapSettings_t settings;
		settings.entities		  = &table;
		settings.multiplayerArena = true;
		settings.academyScene	  = true;
		testFile_t	output;
		mapReport_t report;
		Check( !WriteMap( bad, 0, output, settings, report ) && report.error == MAP_BAD_INPUT,
			   "invalid volume accepted" );
	}
	fixture.lumps[ LUMP_ENTITIES ].Clear( );
}
