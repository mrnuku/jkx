// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/vehicle/Effects.h"
#include "../../../src/game/jkx/jk3mp/vehicle/Effects.h"
#include "../../../src/game/jkx/jk3mp/vehicle/Ground.h"
#include "../../../src/game/jkx/jk3/vehicle/Hover.h"
#include "../../../src/game/jkx/jk3/vehicle/Fighter.h"
#include "../../../src/renderer/EnvironmentTexGen.h"

static_assert( environmentTexGen::Index( -0.9f ) == 0 && environmentTexGen::Index( -1.1f ) == 1023 );
static_assert( environmentTexGen::Index( 1024.5f ) == 0 );
static_assert( environmentTexGen::Project( 1, 0, 0, 1, 0, 0 ).s == 1 );
static_assert( environmentTexGen::Project( 0, 1, 0, 1, 0, 0 ).t == 0 );
static_assert( environmentTexGen::Project( 1, 0, -1, 0, 0.25f, 0.125f ).s == 0.75f );
static_assert( environmentTexGen::Project( 1, 0, -1, 0, 0.25f, 0.125f ).t == 0.125f );

static_assert( jkx::PilotCrashVoiceJK3MP( 0, 0x32, true ) );
static_assert( !jkx::PilotCrashVoiceJK3MP( 0x32, 0x3f, true ) );
static_assert( !jkx::PilotCrashVoiceJK3MP( 0, 0x32, false ) );
static_assert( !jkx::PilotCrashVoiceJK3MP( 0, 0, true ) );

static_assert( jkx::FighterWaterLevelJK3( true, 0, []( int z ) {
				   return z + 24 <= 29;
			   } ) == 1 );
static_assert( jkx::FighterWaterLevelJK3( true, 0, []( int z ) {
				   return z + 24 <= 30;
			   } ) == 2 );
static_assert( jkx::FighterWaterLevelJK3( true, 0, []( int z ) {
				   return z + 24 <= 60;
			   } ) == 3 );
static_assert( jkx::SpeederFrictionJK3( true, false, 50, 1, 0.125f, 0, false ) == 0.75f );
static_assert( jkx::SpeederFrictionJK3( true, true, 50, 1, 0.125f, 1, false ) == 0.625f );
static_assert( jkx::SpeederFrictionJK3( true, true, 50, 1, 0.125f, 2, true ) == 0.75f );
static_assert( jkx::SpeederFrictionJK3( false, true, 50, 1, 0.125f, 0, false ) == 0.975f );
static_assert( jkx::SpeederFrictionJK3( false, false, 50, 1, 0.125f, 1, false ) == 0.625f );
static_assert( jkx::SpeederFrictionJK3( false, false, 50, 1, 0.125f, 2, true ) == 0.75f );
// Campaign swoop height 32, origin at 24. Immersion probes are at 1, 14 and 28.
static_assert( jkx::FighterWaterLevelJK3( false, 8, []( int z ) {
				   return z == -23 || z == -10;
			   } ) == 2 );
static_assert( jkx::SpeederSwimLimitJK3( 60, 200 ) == 60 && jkx::SpeederSwimLimitJK3( 60, 80 ) == 40 );
static_assert( jkx::WaterJumpLedgeJK3MP( 2, false, []( int z ) {
	return z == 4;
} ) );
static_assert( !jkx::WaterJumpLedgeJK3MP( 1, false, []( int z ) {
	return z == 4;
} ) );
static_assert( !jkx::WaterJumpLedgeJK3MP( 3, false, []( int z ) {
	return z == 4;
} ) );
static_assert( !jkx::WaterJumpLedgeJK3MP( 2, true, []( int z ) {
	return z == 4;
} ) );
static_assert( !jkx::WaterJumpLedgeJK3MP( 2, false, []( int z ) {
	return z == 4 || z == 20;
} ) );
static_assert( !jkx::WaterJumpLedgeJK3MP( 2, false, []( int ) {
	return false;
} ) );
static_assert( jkx::WaterJumpLandJK3MP( 20, 10, 0.8f, 0.8f ) );
static_assert( !jkx::WaterJumpLandJK3MP( 20, 11, 0.8f, 0.8f ) );
static_assert( !jkx::WaterJumpLandJK3MP( -1, -1, 0.6f, 0.8f ) );
static_assert( !jkx::WaterJumpActiveJK3MP( 99, 2100 ) && jkx::WaterJumpActiveJK3MP( 100, 2100 ) );
static_assert( jkx::WaterJumpActiveJK3MP( 2099, 2100 ) && !jkx::WaterJumpActiveJK3MP( 2100, 2100 ) );

static_assert( jkx::SpeederSmokeJK3SP( false, 666, 2000 ) && !jkx::SpeederSmokeJK3SP( false, 667, 2000 ) );
static_assert( jkx::SpeederSmokeJK3SP( true, 2000, 2000 ) && !jkx::SpeederSmokeJK3SP( false, 0, 0 ) );
static_assert( jkx::VehicleLoopDueJK3SP( 0, 0 ) && !jkx::VehicleLoopDueJK3SP( 300, 300 ) &&
			   jkx::VehicleLoopDueJK3SP( 301, 300 ) );
static_assert( !jkx::VehicleSmokeDueJK3SP( 49, 50, 0 ) && !jkx::VehicleSmokeDueJK3SP( 50, 50, 1 ) &&
			   jkx::VehicleSmokeDueJK3SP( 50, 50, 0 ) );
static_assert( jkx::ExhaustDrawRangeJK3MP( 0x22 ) == 2 && jkx::ExhaustDrawRangeJK3MP( 0x02 ) == 5 &&
			   jkx::ExhaustDrawRangeJK3MP( 0xdd ) == 0 );
static_assert( jkx::EngineStartsJK3MP( true, 1 ) && !jkx::EngineStartsJK3MP( true, -1 ) &&
			   !jkx::EngineStartsJK3MP( true, 0 ) && !jkx::EngineStartsJK3MP( false, 1 ) );
static_assert( jkx::VehicleFlyByJK3MP( 2101, 100, 251, 250, 2047 * 2047, -1 ) );
static_assert( !jkx::VehicleFlyByJK3MP( 2100, 100, 251, 250, 0, -1 ) );
static_assert( !jkx::VehicleFlyByJK3MP( 2101, 100, 250, 250, 0, -1 ) );
static_assert( !jkx::VehicleFlyByJK3MP( 2101, 100, 251, 250, 2048 * 2048, -1 ) );
static_assert( !jkx::VehicleFlyByJK3MP( 2101, 100, 500, 1, 0, 1 ) );
static_assert( !jkx::VehicleFlyByJK3MP( 2101, 100, 0, 600, 0, 0 ) );
static_assert( jkx::EngineLoopJK3MP( 7, true, false, true ) && !jkx::EngineLoopJK3MP( 0, true, false, true ) );
static_assert( !jkx::EngineLoopJK3MP( 7, false, false, true ) && !jkx::EngineLoopJK3MP( 7, true, true, true ) );
static_assert( !jkx::EngineLoopJK3MP( 7, true, false, false ) );
static_assert( !jkx::VehicleExhaustJK3MP( -1, false, true, true ) &&
			   !jkx::VehicleExhaustJK3MP( 1, true, true, false ) && jkx::VehicleExhaustJK3MP( 1, false, true, false ) );
static_assert( jkx::DetachedSurfacesJK3MP( 0x0d, 0 ) == 0x0c );
static_assert( jkx::DetachedSurfacesJK3MP( 0x0d, 0x0d ) == 0 );
static_assert( jkx::DetachedSurfacesJK3MP( 0x7f, 0x0d ) == 0x70 );
static_assert( jkx::DetachedSurfacesJK3MP( 0, 0x7f ) == 0 );
static_assert( jkx::ShipPartKeyJK3MP( 0 )[ 0 ] == 'l' && jkx::ShipPartKeyJK3MP( 1 )[ 0 ] == 'l' );
static_assert( jkx::ShipPartKeyJK3MP( 2 )[ 0 ] == 'r' && jkx::ShipPartKeyJK3MP( 3 )[ 0 ] == 'r' );
static_assert( jkx::ShipPartKeyJK3MP( 4 )[ 0 ] == 'n' );
static_assert( !jkx::VehiclePulseDueJK3MP( 49, 50 ) && jkx::VehiclePulseDueJK3MP( 50, 50 ) &&
			   jkx::VehiclePulseDueJK3MP( 10, 100 ) );
