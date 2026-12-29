// Copyright (C) 2026 JKX
#include "G0RespawnTest.inl"
#include "ServerSettingsTest.inl"
#include "G0WarmupTest.inl"
#include "G0RotationTest.inl"
#include "D3ChatTest.inl"
#include "D3TeamTest.inl"
#include "D3VoiceTest.inl"
#include "D4TeamTest.inl"
#include "D5ReviewTest.inl"
#include "D6ModeTest.inl"
#include "D7DispenserTest.inl"
#include "X0MPTest.inl"
#include "D7ObjectiveTest.inl"
#include "D7FlagTest.inl"
#include "D8ObjectiveTest.inl"
#include "D8SpawnTest.inl"
#include "D8ClassTest.inl"
#include "D6RelicTest.inl"
#include "D5PowerTest.inl"
#include "D5QueueTest.inl"
#include "D5ResultTest.inl"
#include "D4LimitsTest.inl"
#include "D4TargetTest.inl"
#include "../../../src/game/jkx/mp/TeamLocation.h"

static_assert( !jkx::TeamStatusDueMP( 1000, 0 ) );
static_assert( jkx::TeamStatusDueMP( 1001, 0 ) );
static_assert( !jkx::TeamStatusDueMP( 2001, 2002 ) );
static_assert( jkx::TeamStatusDueMP( 2002, 2002 ) );
static_assert( jkx::TeamStatusDueMP( 30, 2002 ) );
static_assert( jkx::TeamStatusFollowMP( true, true, 1, 0, 2 ) );
static_assert( !jkx::TeamStatusFollowMP( false, true, 1, 0, 2 ) );
static_assert( !jkx::TeamStatusFollowMP( true, true, 1, 1, 2 ) );
static_assert( !jkx::TeamStatusFollowMP( true, true, 1, 2, 2 ) );

#include "ArenaCameraTest.inl"
#include "ArenaScoreTest.inl"
#include "ArenaResultTest.inl"
#include "CampaignSkillTest.inl"
#include "CommandPolicyTest.inl"
#include "BroadcastTest.inl"
#include "ScoreRowsTest.inl"
#include "R4MatchTest.inl"
#include "SiegeStatsTest.inl"
#include "TeamPrintTest.inl"
#include "VehicleReplayTest.inl"
#include "R5MountTest.inl"
#include "RemotePoseTest.inl"
#include "src/game/jkx/mp/Seeing.h"
#include "src/game/jkx/mp/Spectator.h"
static_assert( !jkx::SightDepthMP( 1 ) && jkx::SightDepthMP( 2 ) );
static_assert( jkx::SightAuraMP( false, false, true, false, false ) == jkx::auraMP_t::Yellow );
static_assert( jkx::SightAuraMP( true, false, false, true, false ) == jkx::auraMP_t::Blue );
static_assert( jkx::SightAuraMP( true, true, true, false, true ) == jkx::auraMP_t::Green );
static_assert( jkx::SightAuraMP( true, true, false, true, false ) == jkx::auraMP_t::Red );
#include "src/game/jkx/movement/Stride.h"
#include "src/game/jkx/sp/force/ForceTarget.h"
#include "src/game/jkx/jk3sp/ai/Disarm.h"
#include "src/game/jkx/sp/force/ThrowObject.h"
#include "src/game/jkx/mp/Drain.h"
#include "src/game/jkx/mp/ShaderRemap.h"
#include "src/game/jkx/entity/WeatherPolicy.h"
#include "CloudTest.inl"
#include "N3GaitTest.inl"
#include "N3JediTest.inl"
#include "src/game/jkx/weapon/SaberPickup.h"
static_assert( jkx::ExchangeHandJK3( false, false, false, false ) == 1 );
static_assert( jkx::ExchangeHandJK3( true, false, false, true ) == 2 );
static_assert( jkx::ExchangeHandJK3( true, false, true, true ) == 1 );
static_assert( jkx::ExchangeHandJK3( true, false, true, false ) == 2 );
static_assert( jkx::ExchangeHandJK3( true, true, true, false ) == 1 );

// Raven's Pickup_Saber checks the old hilt only if it was owned. The later
// OpenJK first-pickup override is absent from the Academy release.
static_assert( !jkx::ReplacePrimarySaberJK3( false, false, false, true ) );
static_assert( !jkx::ReplacePrimarySaberJK3( true, false, false, false ) );
static_assert( jkx::ReplacePrimarySaberJK3( true, true, false, false ) );
static_assert( jkx::ReplacePrimarySaberJK3( false, false, true, false ) );
static_assert( jkx::ReplacePrimarySaberJK3( true, false, false, true ) );

namespace {
constexpr bool WeatherPolicies( ) {
	using jkx::gameVariant_t;
	using jkx::weatherKind_t;
	static_assert( jkx::WeatherWindLimit( gameVariant_t::JK3SP ) == 12 );
	static_assert( jkx::WeatherWindLimit( gameVariant_t::JK3MP ) == 10 );
	const jkx::weatherPolicy_t outcast = jkx::WeatherPolicy( gameVariant_t::JK2SP, "FX_Rain", 0, 500, 0, 0.5f );
	const jkx::weatherPolicy_t drizzle = jkx::WeatherPolicy( gameVariant_t::JK3SP, "fx_rain", 0, 40, 0, 1 );
	const jkx::weatherPolicy_t storm   = jkx::WeatherPolicy( gameVariant_t::JK3SP, "fx_rain", 28, 1, 0, 1 );
	const jkx::weatherPolicy_t snow	   = jkx::WeatherPolicy( gameVariant_t::JK3MP, "fx_snow", 1, 40, 0, 0 );
	const jkx::weatherPolicy_t wind	   = jkx::WeatherPolicy( gameVariant_t::JK3MP, "fx_wind", 103, 0, 400, 0 );
	return outcast.kind == weatherKind_t::RAIN && outcast.count == 250 && outcast.wind &&
		   jkx::WeatherPolicy( gameVariant_t::JK2SP, "fx_snow", 0, 1000, 0, 1 ).count == 1000 &&
		   jkx::WeatherPolicy( gameVariant_t::JK2SP, "fx_snow", 0, -1, 0, 1 ).count == 0 &&
		   jkx::WeatherPolicy( gameVariant_t::JK2SP, "fx_rain", 0, 99, 0, 0 ).kind == weatherKind_t::NONE &&
		   jkx::WeatherPolicy( gameVariant_t::JK2MP, "fx_snow", 0, -1, 0, 1 ).kind == weatherKind_t::NONE &&
		   drizzle.kind == weatherKind_t::LIGHT_RAIN && drizzle.count == 500 && drizzle.wind &&
		   storm.kind == weatherKind_t::HEAVY_RAIN && storm.heavyFog && storm.lightning && storm.outsideShake &&
		   jkx::WeatherCloud( storm.kind ).gravity == 2800 &&
		   jkx::WeatherCloud( weatherKind_t::HEAVY_FOG ).count == 70 &&
		   jkx::WeatherPolicy( gameVariant_t::JK3MP, "fx_rain", 0, 3, 0, 0 ).count == 1000 &&
		   jkx::WeatherPolicy( gameVariant_t::JK3MP, "fx_rain", 9, 0, 0, 0 ).kind == weatherKind_t::LIGHT_RAIN &&
		   !jkx::WeatherPolicy( gameVariant_t::JK3MP, "fx_rain", 68, 0, 0, 1 ).lightning &&
		   jkx::WeatherPolicy( gameVariant_t::JK3SP, "fx_snow", 9, 40, 0, 1 ).count == 0 &&
		   jkx::WeatherPolicy( gameVariant_t::JK3SP, "fx_snow", 9, 40, 0, 1 ).fog &&
		   jkx::WeatherPolicy( gameVariant_t::JK3SP, "fx_snow", 0, 40, 0, 0 ).count == 0 && snow.snowWind && snow.fog &&
		   snow.count == 1000 && wind.wind && wind.constantWind && wind.gustingWind && wind.fog && wind.lightFog &&
		   wind.speed == 400 && jkx::WeatherPolicy( gameVariant_t::JK3SP, "fx_wind_zone", 0, 0, 180, 1 ).speed == 180 &&
		   jkx::WeatherPolicy( gameVariant_t::JK3SP, "fx_puff", 0, 11, 0, 0.5f ).count == 5 &&
		   jkx::WeatherPolicy( gameVariant_t::JK3MP, "fx_spacedust", 0, 47, 0, 0 ).count == 47;
}

static_assert( WeatherPolicies( ) );
} // namespace

namespace {
constexpr bool ShaderStateFixture( ) {
	jkx::shaderState_t first;
	jkx::shaderState_t second;
	if ( first.AddRemap( 1, 0, 0 ) || first.AddRemap( 0, -1, 0 ) || first.AddRemap( 0, 0, -1 ) ) {
		return false;
	}
	for ( int i = 0; i < 128; ++i ) {
		if ( !first.AddRemap( i, 101 + i, 123 * i ) ) {
			return false;
		}
	}
	// Replacing a source at capacity retains both its position and the
	// original clocks of subsequent entries replayed to joining clients.
	return !first.AddRemap( 128, 229, 20000 ) && first.AddRemap( 0, 229, 20001 ) && first.count == 128 &&
		   first.entries[ 0 ].sourceIndex == 229 && first.entries[ 0 ].time == 20001 &&
		   first.entries[ 1 ].sourceIndex == 102 && first.entries[ 1 ].time == 123 &&
		   first.entries[ 127 ].sourceIndex == 228 && second.count == 0;
}

static_assert( ShaderStateFixture( ) );
}

#include "AccuracyTest.inl"
#include "HullClearanceTest.inl"
#include "PlacementTest.inl"
#include "WallTest.inl"
#include "EffectRunnerTest.inl"
#include "src/game/jkx/jk3mp/SiegeAmmo.h"

static bool CheckSiegeAmmo( ) {
	for ( int pool = -1; pool <= 600; ++pool ) {
		for ( int secondary = -1; secondary <= 50; ++secondary ) {
			const jkx::siegeAmmoPair_t bits = jkx::PackSiegeAmmo( pool, secondary );
			if ( bits.large < 0 || bits.large > 511 || bits.secondary < 0 || bits.secondary > 511 ) {
				return false;
			}
			if ( pool < 511 && ( bits.large != ( pool < 0 ? 511 : pool ) ||
								 bits.secondary != ( secondary < 0 ? 511 : secondary ) ) ) {
				return false;
			}
			const jkx::siegeAmmoPair_t decoded = jkx::UnpackSiegeAmmo( bits.large, bits.secondary );
			if ( decoded.large != pool || decoded.secondary != secondary ) {
				return false;
			}
		}
	}
	return true;
}

#include "src/game/jkx/jk3mp/SiegeWeapons.h"

constexpr bool CheckSiegeWeapons( ) {
	const jkx::siegeWeapons_t saber	  = jkx::SiegeWeapons( 1 << 3, true, false );
	const jkx::siegeWeapons_t rockets = jkx::SiegeWeapons( 1 << 11, true, true );
	const jkx::siegeWeapons_t pistol  = jkx::SiegeWeapons( 1 << 4, false, false );
	const jkx::siegeWeapons_t mixed =
		jkx::SiegeWeapons( ( 1 << 3 ) | ( 1 << 4 ) | ( 1 << 10 ) | ( 1 << 14 ), true, false );
	const jkx::siegeWeapons_t demo =
		jkx::SiegeWeapons( ( 1 << 7 ) | ( 1 << 11 ) | ( 1 << 12 ) | ( 1 << 13 ), true, false );
	return saber.slot == 2 && saber.mask == 4 && !saber.doubleAmmo && !saber.blaster && rockets.mask == 4352 &&
		   rockets.slot == 8 && rockets.rockets == 1 && !rockets.doubleAmmo && pistol.slot == 0 &&
		   pistol.mask == 4097 && pistol.blaster == 300 && mixed.slot == 2 && mixed.mask == 2181 &&
		   mixed.blaster == 600 && mixed.metalBolts == 600 && mixed.detpack == 20 && mixed.doubleAmmo &&
		   !mixed.powercell && !mixed.rockets && demo.slot == 10 && demo.powercell == 600 && demo.thermal == 20 &&
		   demo.tripmine == 20 && demo.rockets == 10 && !demo.detpack &&
		   jkx::SiegeWeapons( 1 << 15, false, false ).metalBolts == 300 &&
		   jkx::SiegeWeapons( 1 << 16, true, false ).blaster == 600 &&
		   jkx::SiegeWeapons( 1 << 17, false, false ).unsupported == ( 1 << 17 ) &&
		   jkx::SiegeWeapons( ( 1 << 1 ) | ( 1 << 15 ) | ( 1 << 16 ), false, false ).mask == 0xf000;
}

static_assert( CheckSiegeWeapons( ) );

#include "src/game/jkx/jk3mp/SiegeLoadout.h"

static_assert( jkx::SiegeClassSlot( 6, 6, false ) == 6 );
static_assert( jkx::SiegeClassSlot( 6, 0, false ) == 1 );
static_assert( jkx::SiegeClassSlot( 6, 7, false ) == 1 );
static_assert( jkx::SiegeClassSlot( 6, 2, true ) == 0 );
static_assert( jkx::SiegeClassSlot( 0, 0, false ) == 0 );
static_assert( jkx::SiegeClassSlot( 17, 1, false ) == 0 );
static_assert( jkx::SiegeHoldables( 1 << 10 ).eweb );
static_assert( !jkx::SiegeHoldables( 1 << 9 ).eweb );
static_assert( !jkx::SiegeHoldables( 1 << 4 ).medpac );
static_assert( jkx::SiegeHoldables( 1 << 3 ).medpac );
static_assert( jkx::SiegeHoldables( 1 << 1 ).seeker );
static_assert( jkx::SiegeHoldables( 1 << 2 ).shield );
static_assert( jkx::SiegeHoldables( 1 << 5 ).binoculars );
static_assert( jkx::SiegeHoldables( 1 << 6 ).sentry );

#include "src/game/jkx/jk3mp/SnapshotCull.h"

static_assert( jkx::CullSnapshotJK3MP( 6064.0f, 64.0f ) );
static_assert( !jkx::CullSnapshotJK3MP( 6063.5f, 64.0f ) );
static_assert( !jkx::CullSnapshotJK3MP( 1100.0f, 80.0f, 1020.25f ) );
static_assert( jkx::CullSnapshotJK3MP( 1100.25f, 80.0f, 1020.25f ) );
static_assert( !jkx::CullSnapshotJK3MP( 20000.0f, 1.0f, -1.0f ) );
#include "PortalTest.inl"
#include "src/game/jkx/sp/camera/SecurityPolicy.h"

static_assert( jkx::SecurityCommand( true, false, 0, true, true ) == jkx::SECURITY_LEAVE );
static_assert( jkx::SecurityCommand( false, false, 0, true, true ) == jkx::SECURITY_CYCLE );
static_assert( jkx::SecurityCommand( false, true, 1, false, true ) == jkx::SECURITY_JUMP );
static_assert( jkx::SecurityCommand( false, false, -1, false, true ) == jkx::SECURITY_LEAVE );
static_assert( !jkx::SecurityCycleReady( jkx::SECURITY_CYCLE, 500, 500 ) );
static_assert( jkx::SecurityCycleReady( jkx::SECURITY_CYCLE, 501, 500 ) );
static_assert( !jkx::SecurityCycleReady( jkx::SECURITY_LEAVE, 501, 500 ) );
#include "FlybyAttackTest.inl"
#include "FlybyTest.inl"
#include "SpotlightTest.inl"
#include "BeaconTest.inl"
#include "IonCannonTest.inl"
#include "LaserArmTest.inl"
#include "WelderTest.inl"
#include "LightStyleTest.inl"
#include "ExplosionTrailTest.inl"
#include "TargetBeamTest.inl"
#include "LaserTest.inl"
#include "SecretTest.inl"
#include "MusicTargetTest.inl"
#include "SpeakerTest.inl"
#include "ShakeTest.inl"
#include "BodyQueueTest.inl"
#include "TrainTest.inl"
#include "RailTest.inl"
#include "BreakableModelTest.inl"
#include "GasTankTest.inl"
#include "BrushTest.inl"
#include "MPBreakableTest.inl"
#include "UsableDamageTest.inl"
#include "GlassTest.inl"
#include "src/game/jkx/jk3sp/entity/ModelThrow.h"
#include "src/game/jkx/sp/entity/ObjectImpact.h"

static_assert( jkx::ObjectMass( false, 150, 88 ) == 88 );
static_assert( jkx::ObjectMass( true, 150, 88 ) == 150 && jkx::ObjectMass( true, 0, 88 ) == 88 );
static_assert( jkx::ObjectMagnitude( 100, 0, false ) == 2 && jkx::ObjectMagnitude( 100, 5, true ) == 40 );
static_assert( jkx::ObjectImpactDamage( 9, true, false ) == 0 && jkx::ObjectImpactDamage( 10, true, false ) == 10 );
static_assert( jkx::ObjectImpactDamage( 1, false, false ) == 1 && !jkx::ObjectImpactDamage( 100, true, true ) );
static_assert( jkx::ObjectImpactInjury( jkx::gameVariant_t::JK2SP, 400, 50, 8, true ) == 3 );
static_assert( jkx::ObjectImpactInjury( jkx::gameVariant_t::JK3SP, 400, 50, 8, true ) == 4 );
static_assert( jkx::ObjectImpactInjury( jkx::gameVariant_t::JK3SP, 399, 300, 8, true ) == 0 );
static_assert( jkx::ObjectBounceFactor( 50 ) == 1 && jkx::ObjectBounceFactor( 120 ) == 0.5f );

#include "src/game/jkx/force/DoorPolicy.h"
static_assert( jkx::DoorForceDirection( true, false, 25, 50 ) && !jkx::DoorForceDirection( true, true, 25, 50 ) );
static_assert( jkx::DoorForceDirection( false, true, 25, 50 ) && !jkx::DoorForceDirection( false, false, 25, 50 ) );
static_assert( jkx::DoorForceDirection( true, true, 50, 25 ) && jkx::DoorForceDirection( false, false, 50, 25 ) );
static_assert( jkx::DoorForceDirection( true, true, 30, 30 ) && !jkx::DoorForceDirection( false, true, 30, 30 ) );
static_assert( !jkx::DoorForceCandidate( false, 32, 384, 1, 1 ) );
static_assert( jkx::DoorForceCandidate( true, 383, 384, 0.5f, 1 ) && !jkx::DoorForceCandidate( true, 384, 384, 1, 1 ) );
static_assert( jkx::DoorForceCandidate( true, 750, 1024, 0.6f, 0.6f ) &&
			   !jkx::DoorForceCandidate( true, 750, 1024, 0.59f, 0.6f ) );

#include "src/game/jkx/entity/BinaryPolicy.h"
#include "src/game/jkx/entity/DoorPolicy.h"

static_assert( jkx::DoorSecondaryTarget( true, nullptr, "door" )[ 0 ] == 'd' );
static_assert( jkx::DoorSecondaryTarget( false, nullptr, "door" )[ 0 ] == '\0' );
static_assert( jkx::DoorSecondaryTarget( true, "lock", "door" )[ 0 ] == 'l' );
static_assert( jkx::DoorSecondaryTarget( true, "", "door" )[ 0 ] == '\0' );
static_assert( jkx::DoorTriggerClassSP( false, false, true, false ) );
static_assert( jkx::DoorTriggerClassSP( false, true, true, false ) );
static_assert( jkx::DoorTriggerClassSP( true, true, true, false ) );
static_assert( jkx::DoorTriggerClassSP( true, false, false, true ) );
static_assert( !jkx::DoorTriggerClassSP( true, true, false, true ) );
static_assert( !jkx::DoorTriggerClassSP( false, false, false, true ) );
static_assert( !jkx::DoorTriggerClassSP( true, false, false, false ) );

static_assert( jkx::BinaryReturnTime( true, false, 1000, 320, true ) == 320 );
static_assert( jkx::BinaryReturnTime( true, false, 1000, 320, false ) == 1000 );
static_assert( jkx::BinaryReturnTime( false, true, 2000, 0, true ) == -1 );
static_assert( jkx::BinaryReturnTime( false, true, 2000, 0, false ) == 100 );
static_assert( jkx::BinaryReturnTime( false, true, -1000, 0, false ) == -1 );
static_assert( jkx::BinaryReverseTime( 1100, 400, 150 ) == 850 );
static_assert( jkx::BinaryReverseTime( 1100, 400, 450 ) == 1100 );
static_assert( jkx::SpectatorTargetCount( -1 ) == 0 );
static_assert( jkx::SpectatorTargetCount( 33 ) == 32 );

static constexpr bool SpectatorStartsMP( ) {
	jkx::spectatorStarts_t starts = { };
	starts.Add( 0, 3.0f );
	if ( starts.Choices( ) != 1 ) {
		return false;
	}
	starts.Add( 1, 3.0f );
	starts.Add( 2, 5.0f );
	if ( starts.Choices( ) != 1 || starts.indices[ 0 ] != 2 || starts.indices[ 1 ] != 0 || starts.indices[ 2 ] != 1 ) {
		return false;
	}
	for ( int i = 3; i <= 130; ++i ) {
		starts.Add( i, float( i + 10 ) );
	}
	return starts.Choices( ) == 32 && starts.indices[ 0 ] == 130 && starts.indices[ 63 ] == 67;
}

static_assert( SpectatorStartsMP( ) );
static_assert( jkx::SpectatorDoorContact( 255, 255, false, false ) );
static_assert( !jkx::SpectatorDoorContact( 0, 255, false, false ) );
static_assert( !jkx::SpectatorDoorContact( 255, 255, true, false ) );
static_assert( !jkx::SpectatorDoorContact( 255, 255, false, true ) );
static_assert( jkx::DoorTouchAllowed( true, true, 2, 2, false, false ) );
static_assert( !jkx::DoorTouchAllowed( true, true, 2, 1, false, false ) );
static_assert( !jkx::DoorTouchAllowed( true, true, 0, 0, false, false ) );
static_assert( !jkx::DoorTouchAllowed( true, false, 2, 2, false, false ) );
static_assert( !jkx::DoorTouchAllowed( false, true, 0, 0, true, false ) );
static_assert( !jkx::DoorTouchAllowed( true, true, 2, 2, true, false ) );
static_assert( jkx::DoorTouchAllowed( true, true, 2, 2, true, true ) );
static_assert( !jkx::DoorTouchAllowed( true, true, 2, 1, true, true ) );
static_assert( jkx::DoorTouchAllowed( false, false, 0, 0, true, false ) );
static_assert( jkx::DoorSpawnTrigger( true, true, true, true ) && !jkx::DoorSpawnTrigger( false, false, true, false ) );
static_assert( jkx::DoorSpawnTrigger( false, false, false, false ) &&
			   !jkx::DoorSpawnTrigger( false, true, false, false ) );
static_assert( jkx::SpectatorDoorExit( 15, -100, 130 ) == 140 && jkx::SpectatorDoorExit( 16, -100, 130 ) == -110 );

static_assert( jkx::ThrowKnockbackJK3( 0 ) == 200 && jkx::ThrowKnockbackJK3( 60 ) == 140 );
static_assert( jkx::ThrowKnockbackJK3( 100 ) == 100 && jkx::ThrowKnockbackJK3( 4096 ) == 100 );
static_assert( jkx::ThrowHorizontalJK3( 100, 1000, 0, true ) == 1600 );
static_assert( jkx::ThrowHorizontalJK3( 100, 1000, 100, true ) == 800 );
static_assert( jkx::ThrowHorizontalJK3( 100, 1000, 100, false ) == 1000 );
static_assert( jkx::ThrowVerticalJK3( -500, 0, 100, 1000, 10 ) == 100 );
static_assert( jkx::ThrowVerticalJK3( 120, 0.5f, 100, 1000, 100 ) == 870 );

constexpr bool StrideCrossings( ) {
	int cycle = 60;
	if ( !jkx::AdvanceStride( cycle, 0.3f, 16 ) || cycle != 64 || jkx::AdvanceStride( cycle, 0.4f, 16 ) ||
		 cycle != 70 ) {
		return false;
	}
	cycle = 190;
	if ( !jkx::AdvanceStride( cycle, 0.15f, 16 ) || cycle != 192 ) {
		return false;
	}
	cycle = 252;
	return !jkx::AdvanceStride( cycle, 0.5f, 16 ) && cycle == 4;
}

static_assert( StrideCrossings( ) );
static_assert( jkx::StrideSP( jkx::gameVariant_t::JK2SP, true, true, false, false, false, false, 0, 0, false, false )
				   .quietOdds == 0 );
static_assert( jkx::StrideSP( jkx::gameVariant_t::JK3SP, true, true, false, false, false, false, 0, 0, false, false )
				   .quietOdds == 10 );
static_assert( jkx::StrideSP( jkx::gameVariant_t::JK3SP, true, true, false, true, true, false, 0, 0, false, false )
				   .quietOdds == 20 );
static_assert( jkx::StrideSP( jkx::gameVariant_t::JK2SP, true, true, false, false, true, false, 0, 1, true, false )
				   .contact == jkx::footfall_t::WADE );
static_assert( jkx::StrideSP( jkx::gameVariant_t::JK3SP, true, true, false, false, true, false, 0, 1, false, false )
				   .contact == jkx::footfall_t::SPLASH );
static_assert( jkx::StrideSP( jkx::gameVariant_t::JK3SP, false, false, true, false, false, false, 0, 3, true, true )
				   .rate == 0.15f );
static_assert(
	jkx::StrideSP( jkx::gameVariant_t::JK2SP, false, false, true, false, false, true, 5, 0, false, false ).rate == 0 );
static_assert( jkx::StrideSP( jkx::gameVariant_t::JK2SP, false, false, true, false, false, true, 90, 0, false, false )
				   .rate == 0.3f );
static_assert( !jkx::StrideCueSP( jkx::footfall_t::RUN, false, false, false ) );
static_assert( !jkx::StrideCueSP( jkx::footfall_t::RUN, true, false, true ) );
static_assert( jkx::StrideCueSP( jkx::footfall_t::LADDER, true, true, false )[ 0 ] == 'm' );
#include "src/game/jkx/mp/ai/BotTactics.h"
#include "src/game/jkx/sp/ai/Companion.h"
#include "src/game/jkx/sp/ai/Fall.h"

static_assert( !jkx::PredictFatalFall( 2000, false, false, false, false, false ) );
static_assert( jkx::PredictFatalFall( 2001, false, false, true, true, false ) );
static_assert( !jkx::PredictFatalFall( 2001, true, false, false, false, false ) );
static_assert( !jkx::PredictFatalFall( 2001, false, true, true, false, false ) );
static_assert( !jkx::PredictFatalFall( 2001, false, true, false, true, false ) );
static_assert( !jkx::PredictFatalFall( 2001, false, true, false, false, true ) );
static_assert( !jkx::BottomlessFall( -1, 256 ) && !jkx::BottomlessFall( 0, 400 ) && jkx::BottomlessFall( -1, 257 ) );
static_assert( jkx::CrashLandDamageNPC( -299, 0 ) == 0 && jkx::CrashLandDamageNPC( -309, 0 ) == 15 );
static_assert( jkx::CrashLandDamageNPC( -600, 1 ) == 15 && jkx::CrashLandDamageNPC( -600, 2 ) == 0 );
static_assert( jkx::CrashLandDamageNPC( -1200, 2 ) == 15 && jkx::CrashLandDamageNPC( -1200, 3 ) == 0 );
static_assert( !jkx::FatalImpactNPC( 127, 1, 400, -600, 0, 30 ) && jkx::FatalImpactNPC( 128, 1, 400, -600, 0, 30 ) );
static_assert( jkx::FatalImpactNPC( 128, 0.5f, 400, -600, 0, 75 ) &&
			   !jkx::FatalImpactNPC( 128, 0.6f, 400, -600, 0, 75 ) );
#include "src/game/jkx/sp/Spawn.h"
#include "src/game/jkx/jk3sp/ai/Infantry.h"

namespace {
using jkx::infantryOrder_t;
using jkx::weapon_t;

static_assert( jkx::RangedOrderJK3( weapon_t::WP_THERMAL, false, 40000, true, false, true, true, false, 40000 ) ==
			   infantryOrder_t::Pursue );

constexpr infantryOrder_t OrderAt( weapon_t weapon, int range, bool alt = false, bool clear = true,
								   bool saber = false ) {
	return jkx::RangedOrderJK3( weapon, alt, range * range, clear, saber, true, true, true, range * range );
}

static_assert( OrderAt( weapon_t::WP_DISRUPTOR, 127, true ) == infantryOrder_t::Close );
static_assert( OrderAt( weapon_t::WP_DISRUPTOR, 128, true ) == infantryOrder_t::Aim );
static_assert( OrderAt( weapon_t::WP_TUSKEN_RIFLE, 70, true, false ) == infantryOrder_t::Aim );
static_assert( OrderAt( weapon_t::WP_DISRUPTOR, 256 ) == infantryOrder_t::Ordinary );
static_assert( OrderAt( weapon_t::WP_DISRUPTOR, 257 ) == infantryOrder_t::Scope );
static_assert( jkx::TroopEligible( weapon_t::WP_REPEATER, true ) );
static_assert( jkx::BobaSniperReady( 49, 999 ) );
static_assert( !jkx::BobaSniperReady( 50, 0 ) && !jkx::BobaSniperReady( 0, 1000 ) );
static_assert( jkx::BobaBetterPoint( 16, false, 64, false ) && !jkx::BobaBetterPoint( 64, false, 16, false ) );
static_assert( jkx::BobaBetterPoint( 64, true, 16, false ) && !jkx::BobaBetterPoint( 16, false, 64, true ) );
static_assert( !jkx::BobaBetterPoint( 2048 * 2048, true, 1, false ) );
static_assert( jkx::RocketHoming( true, 0 ) && !jkx::RocketHoming( false, 0 ) );
static_assert( !jkx::RocketHoming( true, 1 ) && !jkx::RocketHoming( true, 6 ) );
static_assert( jkx::TroopCanFire( true, 1499 ) && !jkx::TroopCanFire( true, 1500 ) );
static_assert( !jkx::TroopCanFire( false, 0 ) );
static_assert( jkx::HazardStumble( 1, true, true ) == 0 && jkx::HazardStumble( 2, false, false ) == 0 );
static_assert( jkx::HazardStumble( 3, true, true ) == 80 && jkx::HazardStumble( 3, true, false ) == -40 );
static_assert( jkx::HazardStumble( 3, false, true ) == -40 && jkx::HazardStumble( 3, false, false ) == 80 );
static_assert( jkx::TrooperSmackAway( false, 39, 0.95f, true ) );
static_assert( jkx::TrooperSmackAway( false, 39, 1, false ) );
static_assert( !jkx::TrooperSmackAway( false, 40, 0, false ) );
static_assert( !jkx::TrooperSmackAway( true, 39, 0, false ) );
static_assert( !jkx::TrooperSmackAway( false, 39, 1, true ) );
static_assert( jkx::TroopCanKneel( 0.9f, false, 51, 50 ) && !jkx::TroopCanKneel( 1, false, 51, 50 ) );
static_assert( !jkx::TroopCanKneel( 0, true, 51, 50 ) && !jkx::TroopCanKneel( 0, false, 50, 50 ) );
static_assert( jkx::RocketMaintainHeight( 101, 256, 100 ) == 70 );
static_assert( jkx::RocketMaintainHeight( 100, 256, 100 ) == 100 );
static_assert( jkx::RocketMaintainHeight( 201, 600, 0 ) == -4 );
static_assert( jkx::RocketMaintainHeight( 201, 512, 2 ) == 0 );
static_assert( jkx::RocketMaintainHeight( -201, 512, -20 ) == 0 );
static_assert( jkx::RocketMaintainHeight( -200, 512, -20 ) == -20 );
static_assert( jkx::RocketBackoffDelay( 50, false, 5, 0 ) == 0 );
static_assert( jkx::RocketBackoffDelay( 51, false, 0, 30 ) == 30 );
static_assert( jkx::RocketBackoffDelay( 51, false, 30, 0 ) == 29 );
static_assert( jkx::RocketBackoffDelay( 51, false, 1, 0 ) == 0 );
static_assert( jkx::RocketBackoffDelay( 51, true, 0, 30 ) == 0 );
static_assert( !jkx::JetJumpRange( true, 255, 31 ) && jkx::JetJumpRange( true, 255, 32 ) );
static_assert( jkx::JetJumpRange( true, 1200, -1000 ) && !jkx::JetJumpRange( true, 1201, -1000 ) );
static_assert( !jkx::JetJumpRange( false, 751, 0 ) && !jkx::JetJumpRange( false, 500, -451 ) );
static_assert( jkx::BobaResponse( false, 0, 0 ) == jkx::bobaResponse_t::Fall );
static_assert( jkx::BobaResponse( true, 0, 0 ) == jkx::bobaResponse_t::Resist );
static_assert( jkx::BobaResponse( true, 0, 1 ) == jkx::bobaResponse_t::Fall );
static_assert( jkx::BobaResponse( false, 1, 0 ) == jkx::bobaResponse_t::Flip );
static_assert( jkx::BobaResponse( true, 2, 1 ) == jkx::bobaResponse_t::Roll );
static_assert( jkx::BobaDirection( 0.4f, -1 ) == 0 && jkx::BobaDirection( -0.4f, 1 ) == 1 );
static_assert( jkx::BobaDirection( 0.39f, -1 ) == 2 && jkx::BobaDirection( -0.39f, 1 ) == 3 );
static_assert( !jkx::BobaRocketRange( 300 ) && !jkx::BobaRocketRange( 2000 ) && jkx::BobaRocketRange( 301 ) );
static_assert( jkx::BobaFleeBonus( 0 ) == 6000 && jkx::BobaFleeBonus( 5 ) == 1000 && jkx::BobaFleeBonus( 7 ) == 0 );
static_assert( !jkx::RocketShotSafe( weapon_t::WP_ROCKET_LAUNCHER, false, 128 * 128 - 1 ) );
static_assert( jkx::RocketShotSafe( weapon_t::WP_ROCKET_LAUNCHER, false, 128 * 128 ) );
static_assert( !jkx::RocketShotSafe( weapon_t::WP_FLECHETTE, true, 64 ) );
static_assert( jkx::RocketShotSafe( weapon_t::WP_CONCUSSION, true, 64 ) );
static_assert( !jkx::TroopEligible( weapon_t::WP_REPEATER, false ) );
static_assert( !jkx::TroopEligible( weapon_t::WP_NONE, true ) );
static_assert( !jkx::TroopEligible( weapon_t::WP_NOGHRI_STICK, true ) );
static_assert( jkx::TroopPointPass( true, true, true ) == 0 );
static_assert( jkx::TroopPointPass( false, true, true ) == 1 );
static_assert( jkx::TroopPointPass( true, false, true ) == 2 );
static_assert( jkx::TroopPointPass( true, true, false ) == 3 );
static_assert( jkx::TroopRow( 6 ) == 3 && jkx::TroopSide( 2, true ) == -50 && jkx::TroopSide( 1, false ) == 20 );
static_assert( !jkx::SniperMiss( 1, 0, 256 * 256 ) && !jkx::SniperMiss( 5, 0, 320 * 320 ) );
static_assert( jkx::SniperMiss( 1, 3, 320 * 320 ) && !jkx::SniperMiss( 1, 4, 320 * 320 ) );
static_assert( jkx::SniperLagSteps( 5, 0 ) == 0 && jkx::SniperLagSteps( 1, 1 ) == 2 );
static_assert( OrderAt( weapon_t::WP_THERMAL, 127 ) == infantryOrder_t::Punch );
static_assert( OrderAt( weapon_t::WP_THERMAL, 127, false, false ) == infantryOrder_t::Hold );
static_assert( OrderAt( weapon_t::WP_MELEE, 60, false, true, true ) == infantryOrder_t::Throw );
static_assert( OrderAt( weapon_t::WP_MELEE, 64 ) == infantryOrder_t::Hold );
static_assert( OrderAt( weapon_t::WP_MELEE, 65 ) == infantryOrder_t::Pursue );
static_assert( OrderAt( weapon_t::WP_THERMAL, 1024 ) == infantryOrder_t::Pursue );
}

static_assert( jkx::CinematicBurstSpacing( jkx::weapon_t::WP_BRYAR_PISTOL, false, 1 ) == 1000 );
static_assert( jkx::CinematicBurstSpacing( jkx::weapon_t::WP_BLASTER, true, 0 ) == 1500 );
static_assert( jkx::CinematicBurstSpacing( jkx::weapon_t::WP_BLASTER, false, 1 ) == 750 );
static_assert( jkx::CinematicBurstSpacing( jkx::weapon_t::WP_DISRUPTOR, true, 2 ) == 1500 );
static_assert( jkx::CinematicBurstSpacing( jkx::weapon_t::WP_NONE, true, 2 ) == 0 );
static_assert( jkx::TuskenAttack( false, false, 72, 32, 0 ) == jkx::infantryAttack_t::Strike );
static_assert( jkx::TuskenAttack( false, false, 96, 32, 0 ) == jkx::infantryAttack_t::Alternate );
static_assert( jkx::TuskenAttack( false, false, 97, 32, 0 ) == jkx::infantryAttack_t::Chase );
static_assert( jkx::TuskenAttack( true, false, 120, 32, 2999 ) == jkx::infantryAttack_t::Alternate );
static_assert( jkx::TuskenAttack( true, false, 120, 32, 3000 ) == jkx::infantryAttack_t::Chase );
static_assert( jkx::TuskenAttack( true, true, 48, 32, 0 ) == jkx::infantryAttack_t::Sniper );
static_assert( jkx::NoghriMelee( 47 * 47 ) && !jkx::NoghriMelee( 48 * 48 ) );

static_assert( jkx::FollowLeaderAttackJK3( true, true, false, false ) == jkx::followerCombat_t::HUNT );
static_assert( jkx::FollowLeaderAttackJK3( true, false, false, false ) == jkx::followerCombat_t::SHOOT );
static_assert( jkx::FollowLeaderAttackJK3( true, true, true, false ) == jkx::followerCombat_t::WATCH );
static_assert( jkx::FollowLeaderAttackJK3( false, false, false, false ) == jkx::followerCombat_t::WATCH );
static_assert( jkx::FollowLeaderAttackJK3( true, true, false, true ) == jkx::followerCombat_t::SHOOT );

static_assert( !jkx::SurrenderEnabled( false, false, true ) && jkx::SurrenderEnabled( false, true, true ) );
static_assert( jkx::SurrenderRoleJK3( false, false, false, false, false ) );
static_assert( !jkx::SurrenderRoleJK3( true, false, false, false, false ) );
static_assert( !jkx::SurrenderRoleJK3( false, true, false, false, false ) );
static_assert( !jkx::SurrenderRoleJK3( false, false, true, false, false ) );
static_assert( !jkx::SurrenderRoleJK3( false, false, false, true, false ) );
static_assert( !jkx::SurrenderRoleJK3( false, false, false, false, true ) );
static_assert( !jkx::WeaponSearchJK3( true, true, 1, 0 ) && !jkx::WeaponSearchJK3( true, false, 0, 0 ) );
static_assert( !jkx::WeaponSearchJK3( false, false, 1, 0 ) && jkx::WeaponSearchJK3( true, false, 1, 0 ) );
static_assert( jkx::WeaponRetryJK3( 1000, true ) == 10000 && jkx::WeaponRetryJK3( 5000, false ) == 5000 );
static_assert( jkx::EscapePointJK3( 262143, 16384, true ) );
static_assert( !jkx::EscapePointJK3( 262144, 16384, true ) && !jkx::EscapePointJK3( 4, 16383, true ) );
static_assert( !jkx::EscapePointJK3( 4, 16384, false ) );
static_assert( !jkx::EscapeNodeJK3( 9, 8, 0 ) && !jkx::EscapeNodeJK3( 9, 12, 12 ) );
static_assert( jkx::EscapeNodeJK3( 9, 13, 12 ) );
static_assert( jkx::WanderPathJK3( 8 ) && !jkx::WanderPathJK3( 9 ) && !jkx::WanderPathJK3( 10 ) );
static_assert( jkx::FleeThreatRecentJK3( 3099, 100 ) && !jkx::FleeThreatRecentJK3( 3100, 100 ) );

static_assert( !jkx::DefaultScanDue( 199, 100, false, false ) );
static_assert( jkx::DefaultScanDue( 200, 100, false, false ) );
static_assert( !jkx::DefaultScanDue( 200, 100, true, false ) );
static_assert( !jkx::DefaultScanDue( 200, 100, false, true ) );
static_assert( !jkx::ReleaseLeaderJK3( false, false, 0 ) );
static_assert( !jkx::ReleaseLeaderJK3( true, true, 1 ) );
static_assert( jkx::ReleaseLeaderJK3( true, true, 0 ) );
static_assert( jkx::ReleaseLeaderJK3( true, false, 0 ) );

static_assert( jkx::LeaderDistance( false, 0 ) == 96 && jkx::LeaderDistance( true, 0 ) == 110 );
static_assert( jkx::LeaderDistance( true, 180 ) == 180 && jkx::LeaderDistance( false, 180 ) == 180 );
static_assert( jkx::FollowBackupJK3( true, false ) == 65 && jkx::FollowBackupJK3( false, false ) == 0 );
static_assert( jkx::FollowBackupJK3( true, true ) == 0 );
static_assert( !jkx::CloseOnLeaderJK3( 64, 32, true, false ) );
static_assert( !jkx::CloseOnLeaderJK3( 65, 110, true, false ) );
static_assert( !jkx::CloseOnLeaderJK3( 109, 110, true, false ) );
static_assert( jkx::CloseOnLeaderJK3( 110, 110, true, false ) );
static_assert( !jkx::CloseOnLeaderJK3( 200, 110, false, false ) );
static_assert( !jkx::CloseOnLeaderJK3( 200, 110, true, true ) );
static_assert( !jkx::WithinBackupRangeJK2( 8100, 96 ) );
static_assert( jkx::WithinBackupRangeJK2( 2304, 96 ) );

static_assert( jkx::CompanionAlert( jkx::gameVariant_t::JK2SP, true, false ) == jkx::alertResponse_t::REMEMBER );
static_assert( jkx::CompanionAlert( jkx::gameVariant_t::JK2SP, false, true ) == jkx::alertResponse_t::SKIP_REPEAT );
static_assert( jkx::CompanionAlert( jkx::gameVariant_t::JK3SP, false, true ) == jkx::alertResponse_t::INSPECT );
static_assert( jkx::CompanionAlert( jkx::gameVariant_t::JK3SP, true, false ) == jkx::alertResponse_t::INSPECT );
static_assert( !jkx::RetreatToItem( false, false, true, 400, 128 ) );
static_assert( jkx::RetreatToItem( false, false, true, 401, 128 ) );
static_assert( jkx::RetreatToItem( true, true, true, 399, 128 ) );
static_assert( !jkx::RetreatToItem( false, true, true, 401, 128 ) );
static_assert( !jkx::RetreatToItem( true, true, true, 127, 128 ) );
static_assert( !jkx::RetreatToItem( true, false, false, 500, 128 ) );
static_assert( jkx::CampPose( jkx::WPFLAG_SNIPEORCAMP, 1, true, true, 0, 5 ) == jkx::campPose_t::crouch );
static_assert( jkx::CampPose( jkx::WPFLAG_SNIPEORCAMPSTAND, 2, true, false, 1, 4 ) == jkx::campPose_t::stand );
static_assert( jkx::CampPose( jkx::WPFLAG_SNIPEORCAMP, 1, true, false, 1, 5 ) == jkx::campPose_t::none );
static_assert( jkx::CampPose( jkx::WPFLAG_SNIPEORCAMP, 2, false, true, 1, 5 ) == jkx::campPose_t::none );
static_assert( jkx::CampPose( jkx::WPFLAG_SNIPEORCAMP, 2, true, true, 2, 5 ) == jkx::campPose_t::none );
static_assert( jkx::CampPose( jkx::WPFLAG_SNIPEORCAMP, 2, true, true, 12, 5 ) == jkx::campPose_t::none );
static_assert( jkx::CampPose( jkx::WPFLAG_SNIPEORCAMP, 2, true, true, 0, 0 ) == jkx::campPose_t::none );
static_assert( jkx::CampPose( 0, 2, true, true, 0, 1 ) == jkx::campPose_t::none );
static_assert( jkx::CampDeadline( 500, 0 ) == 30500 && jkx::CampDeadline( 500, 14999 ) == 45499 );
static_assert( jkx::ContinueCamping( 30500, 30500, false, true, 0 ) );
static_assert( !jkx::ContinueCamping( 30501, 30500, false, true, 0 ) );
static_assert( !jkx::ContinueCamping( 30000, 30500, true, true, 0 ) );
static_assert( !jkx::ContinueCamping( 30000, 30500, false, true, 2 ) );
static_assert( jkx::BotMayHeal( false, 49, 1, 26, false, true ) );
static_assert( !jkx::BotMayHeal( true, 49, 1, 65, false, true ) && jkx::BotMayHeal( true, 49, 1, 66, false, true ) );
static_assert( !jkx::BotMayHeal( true, 49, 2, 60, true, false ) && jkx::BotMayHeal( true, 49, 2, 61, true, false ) );
static_assert( !jkx::BotMayHeal( true, 49, 3, 50, true, false ) && jkx::BotMayHeal( true, 49, 3, 51, true, false ) );
static_assert( !jkx::BotMayHeal( false, 49, 1, 26, true, true ) );
static_assert( !jkx::BotMayHeal( false, 49, 1, 26, false, false ) );
static_assert( !jkx::BotMayHeal( false, 49, 1, 25, false, true ) );
static_assert( jkx::BotMayHeal( false, 49, 2, 26, true, false ) );
static_assert( jkx::WaypointStatus( 1500, 1500, 10000, false ) == jkx::routeStatus_t::travel );
static_assert( jkx::WaypointStatus( 1501, 1500, 10000, false ) == jkx::routeStatus_t::lostSight );
static_assert( jkx::WaypointStatus( 10001, 10500, 10000, false ) == jkx::routeStatus_t::timeout );
static_assert( jkx::WaypointStatus( 10000, 10500, 10000, true ) == jkx::routeStatus_t::shield );
static_assert( jkx::WaypointSeenTime( 300, 1500, 0, false ) == 1500 );
static_assert( jkx::WaypointSeenTime( 300, 1500, jkx::WPFLAG_NOVIS, false ) == 1800 );
static_assert( jkx::WaypointSeenTime( 300, 1500, 0, true ) == 1800 );
static_assert( jkx::WaypointOverStop( 94.125f, 72.25f ) );
static_assert( jkx::WaypointOverStop( 984.125f, 960.25f ) );
static_assert( !jkx::WaypointOverStop( 99, 100 ) );
static_assert( !jkx::WaypointOverStop( 164, 100 ) );
static_assert( jkx::WaitingForNow( 15.9f, 100.1f, true ) );
static_assert( !jkx::WaitingForNow( 16.0f, 100.1f, true ) );
static_assert( !jkx::WaitingForNow( 15.9f, 100.0f, true ) );
static_assert( !jkx::WaitingForNow( 0, 900, false ) );
static_assert( jkx::WaitForFunc( jkx::WPFLAG_WAITFORFUNC, false ) );
static_assert( !jkx::WaitForFunc( jkx::WPFLAG_WAITFORFUNC, true ) );
static_assert( jkx::WaitForFunc( jkx::WPFLAG_NOMOVEFUNC, true ) );
static_assert( !jkx::WaitForFunc( jkx::WPFLAG_NOMOVEFUNC, false ) );
static_assert( jkx::NextWaypoint( 1, 3, false ) == 2 );
static_assert( jkx::NextWaypoint( 1, 3, true ) == 0 );
static_assert( jkx::NextWaypoint( 0, 3, true ) == -1 );
static_assert( jkx::NextWaypoint( 2, 3, false ) == -1 );
static_assert( !jkx::DangerInRange( 800, 800, true ) );
static_assert( jkx::DangerInRange( 799, 800, true ) );
static_assert( !jkx::DangerInRange( 400, 800, false ) );
static_assert( jkx::DangerInRange( 199, 400, false ) );
static_assert( !jkx::MayScanDanger( 5000, 1000 ) && jkx::MayScanDanger( 5001, 1000 ) );
static_assert( jkx::BotDestinationDeadline( 5000, false, true ) == 5500 );
static_assert( jkx::JumpRequirement( 0, 500, 300 ) == 0 );
static_assert( jkx::JumpRequirement( jkx::WPFLAG_JUMP, 128, 128 ) == 0 );
static_assert( jkx::JumpRequirement( jkx::WPFLAG_JUMP, 129, 0 ) == 999 );
static_assert( jkx::JumpRequirement( jkx::WPFLAG_JUMP, 0, 501 ) == 999 );
static_assert( !jkx::PassWayCheck( true, 0, 65, 999, 3 ) );
static_assert( jkx::PassWayCheck( false, 0, -180, 999, 0 ) );
static_assert( !jkx::PassWayCheck( true, jkx::WPFLAG_ONEWAY_FWD, 0, 0, 0 ) );
static_assert( !jkx::PassWayCheck( false, jkx::WPFLAG_ONEWAY_BACK, 0, 0, 0 ) );
static_assert( jkx::PassWayCheck( false, jkx::WPFLAG_ONEWAY_FWD, 64, 2, 1 ) );
static_assert( !jkx::PassWayCheck( false, 0, 65, 2, 1 ) );
static_assert( jkx::PassWayCheck( true, 0, 65, 2, 2 ) );
static_assert( !jkx::BotTouchesDestination( 32.0f ) );
static_assert( jkx::BotTouchesDestination( 31.99f ) );
static_assert( jkx::BotDestinationDeadline( 500, false ) == 4000 );
static_assert( jkx::BotDestinationDeadline( 500, true ) == 10500 );
static_assert( !jkx::BotMayGrabDestination( 4000, 4000 ) );
static_assert( jkx::BotMayGrabDestination( 4000, 4001 ) );

constexpr bool BotForgetsDisconnectedEnemy( ) {
	int enemy = 2;
	int hate  = 3;
	jkx::ForgetRevenge( 1, enemy, hate );
	if ( enemy != 2 || hate != 3 ) {
		return false;
	}
	jkx::ForgetRevenge( 2, enemy, hate );
	return enemy == -1 && hate == 0;
}

static_assert( BotForgetsDisconnectedEnemy( ) );

using jkx::ShouldSecondaryFire;
using jkx::botFire_t;
static_assert( ShouldSecondaryFire( 0, 299, 0, -1, 700, 0, true ) == botFire_t::secondary );
static_assert( ShouldSecondaryFire( 0, 299, 0, 701, 700, 0, true ) == botFire_t::release );
static_assert( ShouldSecondaryFire( 0, 299, 0, -1, 700, 0 ) == botFire_t::primary );
static_assert( ShouldSecondaryFire( 5, 599, 14, -1, 0, 0, true ) == botFire_t::primary );
static_assert( ShouldSecondaryFire( 5, 599, 15, -1, 0, 0, true ) == botFire_t::secondary );
static_assert( ShouldSecondaryFire( 0, 299, 2, -1, 700, 0 ) == botFire_t::secondary );
static_assert( ShouldSecondaryFire( 0, 300, 2, -1, 700, 0 ) == botFire_t::primary );
static_assert( ShouldSecondaryFire( 0, 350, 2, 701, 700, 0 ) == botFire_t::release );
static_assert( ShouldSecondaryFire( 1, 240, 2, -1, 0, 0 ) == botFire_t::primary );
static_assert( ShouldSecondaryFire( 4, 301, 5, -1, 0, 0 ) == botFire_t::secondary );
static_assert( ShouldSecondaryFire( 5, 250, 8, -1, 0, 0 ) == botFire_t::primary );
static_assert( ShouldSecondaryFire( 5, 599, 8, -1, 0, 0 ) == botFire_t::secondary );
static_assert( ShouldSecondaryFire( 8, 400, 2, 5001, 0, 0 ) == botFire_t::release );
static_assert( ShouldSecondaryFire( 8, 400, 2, 1500, 0, 750 ) == botFire_t::release );
static_assert( ShouldSecondaryFire( 8, 400, 2, 1500, 0, 749 ) == botFire_t::secondary );
static_assert( jkx::BotIsAChickenWuss( 39, 2, true, true, 64 ) );
static_assert( !jkx::BotIsAChickenWuss( 40, 2, true, true, 64 ) );
static_assert( jkx::BotIsAChickenWuss( 100, 2, false, false, 256 ) );
static_assert( !jkx::BotIsAChickenWuss( 100, 1, false, true, 512 ) );
static_assert( jkx::BotWeaponCanLead( 3 ) == 0 );
#include "src/game/jkx/mp/ClientSound.h"
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK2SP, true, true, 101, 101, 100 ) == jkx::clientSound_t::NONE );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK3SP, true, true, 101, 101, 100 ) == jkx::clientSound_t::NONE );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK2MP, true, true, 101, 101, 100 ) == jkx::clientSound_t::FRY );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK3MP, true, true, 101, 101, 100 ) == jkx::clientSound_t::HACK );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK3MP, true, false, 101, 101, 100 ) == jkx::clientSound_t::HEAL );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK3MP, true, false, 100, 101, 100 ) ==
			   jkx::clientSound_t::SUPPLY );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK3MP, true, false, 99, 100, 100 ) == jkx::clientSound_t::FRY );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK3MP, false, false, 99, 100, 100 ) == jkx::clientSound_t::NONE );
static_assert( jkx::ClientSoundChange( jkx::clientSound_t::NONE, jkx::clientSound_t::FRY, true ).start );
static_assert( !jkx::ClientSoundChange( jkx::clientSound_t::FRY, jkx::clientSound_t::FRY, true ).start );
static_assert( !jkx::ClientSoundChange( jkx::clientSound_t::FRY, jkx::clientSound_t::NONE, false ).stop );
static_assert( jkx::ClientSoundChange( jkx::clientSound_t::FRY, jkx::clientSound_t::NONE, true ).stop );
static_assert( jkx::ClientSoundChange( jkx::clientSound_t::FRY, jkx::clientSound_t::HACK, true ).stop );
static_assert( jkx::ClientSoundChange( jkx::clientSound_t::FRY, jkx::clientSound_t::HACK, true ).start );
#include "src/game/jkx/mp/PlayerDefinition.h"
#include "src/game/jkx/mp/ForceLoadout.h"
#include "src/game/jkx/mp/Armor.h"
#include "src/game/jkx/mp/Damage.h"
#include "src/game/jkx/mp/Pain.h"
#include "src/game/jkx/mp/TeamForce.h"
#include "src/game/jkx/mp/Use.h"

static_assert( jkx::UseWeaponReadyJK3MP( false, false, false, false ) );
static_assert( !jkx::UseWeaponReadyJK3MP( false, true, false, false ) );
static_assert( !jkx::UseWeaponReadyJK3MP( false, false, true, false ) );
static_assert( !jkx::UseWeaponReadyJK3MP( false, false, false, true ) );
static_assert( jkx::UseWeaponReadyJK3MP( true, true, false, false ) );
static_assert( !jkx::UseReadyMP( 0, 0, true ) );
static_assert( !jkx::UseReadyMP( 200, 200, true ) );
static_assert( jkx::UseReadyMP( 201, 200, true ) );
static_assert( !jkx::UseReadyMP( 201, 200, false ) );
static_assert( !jkx::ValidUseTargetMP( false, false, false, false, 0, 1, false ) );
static_assert( jkx::ValidUseTargetMP( false, true, true, false, 0, 1, false ) );
static_assert( !jkx::ValidUseTargetMP( true, true, true, false, 0, 1, false ) );
static_assert( !jkx::ValidUseTargetMP( true, true, false, true, 1, 1, false ) );
static_assert( jkx::ValidUseTargetMP( true, true, false, true, 2, 1, false ) );
static_assert( jkx::ValidUseTargetMP( true, true, false, true, 1, 1, true ) );
static_assert( jkx::ButtonHoldTimeJK3MP( false, 350 ) == 350 );
static_assert( jkx::ButtonHoldTimeJK3MP( true, 350 ) == 500 );

static constexpr bool CheckButtonHoldJK3MP( ) {
	jkx::buttonHoldJK3MP_t hold;
	return !hold.Receive( 2, 1, 100, 350 ) && !hold.Receive( 2, 2, 100, 501 ) && !hold.Receive( 2, 2, 100, 0 ) &&
		   hold.Receive( 2, 2, 100, 350 ) && hold.Active( 2, 449 ) && !hold.Active( 2, 450 ) &&
		   !hold.Active( 3, 200 ) && hold.Receive( 2, 3, 500, -500 ) && !hold.Receive( 2, 2, 550, 500 ) &&
		   !hold.Receive( 3, 3, 490, 500 ) && hold.console && !hold.Active( 2, 500 ) && hold.Active( 3, 999 ) &&
		   !hold.Active( 3, 1000 );
}

static_assert( CheckButtonHoldJK3MP( ) );

#include "src/game/jkx/jk3mp/Pistol.h"
#include "src/game/jkx/jk3mp/SaberContact.h"
#include "src/game/jkx/mp/DuelResult.h"
#include "src/game/jkx/jk3mp/PowerDuel.h"
#include "src/game/jkx/mp/Flag.h"
#include "src/game/jkx/jk3mp/ai/BotPopulation.h"
#include "src/game/jkx/mp/ai/BotSaber.h"
#include "src/game/jkx/mp/ai/BotTeam.h"

static_assert( jkx::BotFiringMP( true, false ) && jkx::BotFiringMP( false, true ) );
static_assert( !jkx::BotFiringMP( true, true ) && !jkx::BotFiringMP( false, false ) );
static_assert( jkx::BotTeamPowerMP( 50, 50, 51, 1, 1 ) == jkx::forceLoadout_t::TeamHeal );
static_assert( jkx::BotTeamPowerMP( 50, 50, 50, 1, 2 ) == jkx::forceLoadout_t::TeamForce );
static_assert( jkx::BotTeamPowerMP( 51, 50, 25, 1, 3 ) == -1 );
static_assert( jkx::BotTeamPowerMP( 1, 1, 100, 0, 0 ) == -1 );

static_assert( jkx::BotCycleSaberMP( 1, 3, 76, true ) );
static_assert( !jkx::BotCycleSaberMP( 1, 3, 76, false ) );
static_assert( jkx::BotCycleSaberMP( 1, 3, 75, false ) );
static_assert( !jkx::BotCycleSaberMP( 2, 2, 41, true ) );
static_assert( jkx::BotCycleSaberMP( 2, 2, 40, true ) );
static_assert( !jkx::BotCycleSaberMP( 6, 3, 100, true ) );
static_assert( !jkx::BotCycleSaberMP( 7, 3, 100, true ) );
static_assert( !jkx::BotCanThrowMP( 7, 400, false, 1, 0 ) );
static_assert( !jkx::BotCanThrowMP( 1, 400, false, 50, 50 ) );
static_assert( jkx::BotCanThrowMP( 6, 129, false, 51, 50 ) );
static_assert( !jkx::BotCanThrowMP( 1, 800, false, 51, 50 ) );
static_assert( jkx::BotCanThrowMP( 7, 301, true, 51, 100 ) );
static_assert( !jkx::BotCanThrowMP( 1, 300, true, 51, 100 ) );
static_assert( jkx::BotWeaponBlockableMP( 2 ) && !jkx::BotWeaponBlockableMP( 12 ) );
#include "src/game/jkx/mp/ai/BotFlag.h"

static_assert( jkx::CommanderBotCTFAI( 0, false, false ) == jkx::ctfState_t::attacker );
static_assert( jkx::CommanderBotCTFAI( 1, false, false ) == jkx::ctfState_t::defender );
static_assert( jkx::CommanderBotCTFAI( 0, false, true ) == jkx::ctfState_t::attacker );
static_assert( jkx::CommanderBotCTFAI( 2, false, true ) == jkx::ctfState_t::retrieval );
static_assert( jkx::CommanderBotCTFAI( 0, true, true ) == jkx::ctfState_t::retrieval );
static_assert( jkx::CommanderBotCTFAI( 2, true, true ) == jkx::ctfState_t::attacker );
static_assert( jkx::CommanderBotCTFAI( 3, true, false ) == jkx::ctfState_t::guardCarrier );
static_assert( jkx::FlagCarrierOrder( 1, 1, true ) == jkx::ctfState_t::retrieval );
static_assert( jkx::FlagCarrierOrder( 2, 0, true ) == jkx::ctfState_t::retrieval );
static_assert( jkx::FlagCarrierOrder( 2, 1, true ) == jkx::ctfState_t::getFlagHome );

static_assert( !jkx::CheckMinimumPlayersJK3( 9999, 0, false ) );
static_assert( jkx::CheckMinimumPlayersJK3( 10000, 0, false ) );
static_assert( !jkx::CheckMinimumPlayersJK3( 10000, 0, false, true ) );
static_assert( !jkx::CheckMinimumPlayersJK3( 19999, 20000, false ) );
static_assert( !jkx::CheckMinimumPlayersJK3( 20000, 20000, true ) );
static_assert( jkx::RemovalCandidateJK3( -1, 0, false, false ) == 0 );
static_assert( jkx::RemovalCandidateJK3( 0, 1, false, false ) == 0 );
static_assert( jkx::RemovalCandidateJK3( 0, 2, true, true ) == 0 );
static_assert( jkx::RemovalCandidateJK3( 0, 3, true, false ) == 3 );
#include "src/game/jkx/jk2mp/ForceRegen.h"
#include "src/game/jkx/jk3mp/ForceRegen.h"
#include "D6ForceTest.inl"
#include "src/game/jkx/vehicle/Boarding.h"
#include "src/game/jkx/jk3mp/vehicle/Boarding.h"
#include "src/game/jkx/sp/vehicle/WalkerDriver.h"
#include "src/game/mp/match/MatchDeadline.h"
#include "src/game/jkx/sp/script/ActorPolicy.h"
#include "src/game/jkx/sp/combat/ScriptDamage.h"
static_assert( jkx::ScriptWeaponDamageSP( true, true, false, false, false ) );
static_assert( !jkx::ScriptWeaponDamageSP( false, true, false, false, true ) );
static_assert( jkx::ScriptWeaponDamageSP( false, true, false, true, false ) );
static_assert( !jkx::ScriptWeaponDamageSP( false, true, true, true, false ) );
static_assert( jkx::ScriptWeaponDamageSP( false, false, true, false, true ) );
static_assert( !jkx::ScriptWeaponDamageSP( true, false, true, false, false ) );
static_assert( jkx::ClearDismemberedSP( false, 4, false, true ) && !jkx::ClearDismemberedSP( true, 4, false, true ) );
static_assert( jkx::ClearDismemberedSP( true, 11381138, false, true ) );
static_assert( !jkx::ClearDismemberedSP( true, 3, true, false ) && jkx::ClearDismemberedSP( true, 3, true, true ) );
#include "src/game/jkx/ai/Facing.h"
#include "src/game/jkx/ai/Locomotion.h"
static_assert( jkx::FacingExactSP( -0.01f, 0.01f ) );
static_assert( !jkx::FacingExactSP( 0.02f, 0 ) && !jkx::FacingExactSP( 0, -0.02f ) );
static_assert( jkx::ScriptCommandByte( 128 ) == -128 && jkx::ScriptCommandByte( 255 ) == -1 );
static_assert( jkx::ScriptCommandSpeed( 300, true, false, true ) == 225 );
static_assert( jkx::ScriptCommandSpeed( 300, true, true, true ) == 300 );
static_assert( jkx::ScriptVital( 150, 100, false, false ) == 150 );
static_assert( jkx::ScriptVital( 150, 100, true, false ) == 100 );
static_assert( jkx::ScriptVital( -10, 100, false, false ) == 0 );
static_assert( jkx::ScriptVital( -10, 100, true, true ) == -10 );
static_assert( jkx::ScriptVital( 120, 100, true, true ) == 100 );
static_assert( jkx::ScriptDesiredPitch( -80, 45, 50 ) == -44 );
static_assert( jkx::ScriptDesiredPitch( 80, 45, 50 ) == 49 );
static_assert( jkx::ScriptDesiredPitch( -1, 0, 0 ) == -1 );
#include "src/game/jkx/sp/script/AnimationHold.h"
#include "src/game/jkx/jk3/gamesys/Taunt.h"

constexpr jkx::animationHold_t holdBoth	 = jkx::animationHold_t{ 0, 0 }.Set( 100, -1, true, true );
constexpr jkx::animationHold_t holdLower = holdBoth.Set( 200, 125, false, true );
static_assert( holdLower.Pending( 324 ).lower == 325 );
static_assert( holdLower.Pending( 325 ).lower == 0 && holdLower.Pending( 325 ).upper == -1 );
static_assert( holdLower.Set( 300, 0, true, false ).Pending( 300 ).lower == 325 );
static_assert( holdLower.Set( 300, 0, true, false ).Pending( 325 ).Done( ) );
static_assert( holdLower.Set( 300, 0, true, true ).Done( ) );
static_assert( !jkx::CanReplaceLockedAnimation( true, true, true, false ) );
static_assert( jkx::CanReplaceLockedAnimation( true, true, true, true ) );
static_assert( jkx::CanReplaceLockedAnimation( true, false, true, false ) );
static_assert( jkx::CanReplaceLockedAnimation( false, true, true, false ) );
#include "src/game/jkx/sp/Landing.h"

constexpr jkx::landingSP_t PlayerLanding( bool academy, float drop, bool roll = false, int water = 0,
										  bool noDamage = false, int sinceSpawn = 501 ) {
	return jkx::CrashLandSP( academy ? jkx::gameVariant_t::JK3SP : jkx::gameVariant_t::JK2SP, true, drop, 128, 500,
							 water, false, roll, noDamage, sinceSpawn );
}

constexpr jkx::landingSP_t PadLanding( bool academy, bool roll = false, int water = 0 ) {
	return jkx::CrashLandSP( academy ? jkx::gameVariant_t::JK3SP : jkx::gameVariant_t::JK2SP, true, 600, 128, 900,
							 water, false, roll, false, 501, true );
}

static_assert( PadLanding( false ).severity == 21 && PadLanding( false ).damage == 0 );
static_assert( PadLanding( true ).severity == 21 && PadLanding( true ).damage == 0 );
static_assert( PadLanding( false ).cue == jkx::landingCue_t::SHORT_FALL );
static_assert( PadLanding( true ).cue == jkx::landingCue_t::SHORT_FALL );
static_assert( PadLanding( false, true ).severity == 10.5f );
static_assert( PadLanding( true, true, 2 ).severity == 10.5f * 0.4f );
static_assert( PlayerLanding( false, 96 ).cue == jkx::landingCue_t::FOOT );
static_assert( PlayerLanding( true, 96 ).cue == jkx::landingCue_t::NONE );
static_assert( PlayerLanding( true, 96 ).alertRadius == 32 );
static_assert( PlayerLanding( false, 97 ).change == -8 );
static_assert( PlayerLanding( true, 188 ).alertRadius == 128 );
static_assert( PlayerLanding( true, 228 ).damage == 12 && PlayerLanding( true, 228 ).change == -16 );
static_assert( PlayerLanding( false, 278 ).damage == 18 && PlayerLanding( false, 278 ).change == -24 );
static_assert( PlayerLanding( true, 278, false, 0, true ).damage == 0 &&
			   PlayerLanding( true, 278, false, 0, true ).change == -24 );
static_assert( !PlayerLanding( true, 278, false, 0, false, 500 ).resetStride );
static_assert( PlayerLanding( false, 328, true, 1 ).severity == 50 );
static_assert( PlayerLanding( true, 328, true, 2 ).severity == 20 );
static_assert( jkx::CrashLandSP( jkx::gameVariant_t::JK3SP, false, 0, 128, 500, 2, false, true, false, 501 ).severity ==
			   2.5f );
static_assert( jkx::CheckQuietLanding( PlayerLanding( true, 96 ), true ) );
static_assert( !jkx::CheckQuietLanding( PlayerLanding( true, 96, true ), true ) );
static_assert( !jkx::CheckQuietLanding( PlayerLanding( true, 96 ), false ) );
static_assert( !jkx::LandingVoice( jkx::gameVariant_t::JK2SP, false, 1 ) &&
			   jkx::LandingVoice( jkx::gameVariant_t::JK3SP, false, 1 ) );
#include "src/game/jkx/sp/script/FramePolicy.h"

static_assert( jkx::SolidClipMask( 5, 2, false, 0, false ) == 7 );
static_assert( jkx::SolidClipMask( 5, 2, true, 64, false ) == 7 );
static_assert( jkx::SolidClipMask( 5, 2, false, 0, true ) == 5 );
static_assert( jkx::SolidClipMask( 5, 2, true, 64, true ) == 5 );
static_assert( jkx::SolidClipMask( 5, 2, true, 32, true ) == 7 );
static_assert( jkx::SolidClipMask( 7, 2, true, 64, true ) == 7 );
static_assert( jkx::NonSolidClipMask( 7, 2, true, 32 ) == 5 );
static_assert( jkx::NonSolidClipMask( 5, 2, true, 0 ) == 5 );
static_assert( jkx::NonSolidClipMask( 7, 2, true, 64 | 32 ) == 7 );
static_assert( jkx::NonSolidClipMask( 7, 2, false, 0 ) == 7 );
static_assert( jkx::NextModelFrame( 0, 0, 4 ) == 1 );
static_assert( jkx::NextModelFrame( 4, 0, 4 ) == 4 );
static_assert( jkx::NextModelFrame( 3, 1, 3, true ) == 1 );
static_assert( jkx::NextModelFrame( 1, 3, 1, true ) == 3 );
static_assert( jkx::NextModelFrame( 2, 1, 3, true ) == 3 );
static_assert( jkx::NextModelFrame( 1, 1, 1, true ) == 1 );
static_assert( jkx::NextModelFrame( 3, 4, 0 ) == 2 );
static_assert( jkx::NextModelFrame( 0, 2, 4 ) == 2 );
static_assert( jkx::SetAnimFrame( 3, 2, 4, 1 ) == 3 );
static_assert( jkx::SetAnimFrame( 3, 2, 4, 9 ) == 4 );
static_assert( jkx::ScriptAggression( 1 ) && jkx::ScriptAggression( 5 ) );
static_assert( !jkx::ScriptAggression( 0 ) && !jkx::ScriptAggression( 6 ) );
static_assert( jkx::ScriptSurvives( 1, -8, true, false ) );
static_assert( jkx::ScriptSurvives( 10, 0, true, false ) );
static_assert( !jkx::ScriptSurvives( 10, 5, true, false ) );
static_assert( !jkx::ScriptSurvives( 0, -4, true, false ) );
static_assert( !jkx::ScriptSurvives( 10, -1, false, false ) );
static_assert( !jkx::ScriptSurvives( 10, -1, true, true ) );
#include "src/game/jkx/sp/script/ObjectiveState.h"
static_assert( jkx::CarrySessionObjective( jkx::GAME_JK2, false ) );
static_assert( jkx::CarrySessionObjective( jkx::GAME_JK3, true ) );
static_assert( !jkx::CarrySessionObjective( jkx::GAME_JK3, false ) );
static_assert( !jkx::CarrySessionObjective( jkx::TITLE_UNSET, true ) );
static_assert( !jkx::PendingObjective( 0 ) );
static_assert( jkx::PendingObjective( jkx::OBJECTIVE_VISIBLE ) );
static_assert( !jkx::PendingObjective( jkx::OBJECTIVE_COMPLETE ) );
static_assert( !jkx::PendingObjective( jkx::OBJECTIVE_FAILED ) );
static_assert( !jkx::PendingObjective( jkx::OBJECTIVE_VISIBLE | jkx::OBJECTIVE_COMPLETE ) );
static_assert( !jkx::PendingObjective( jkx::OBJECTIVE_VISIBLE | jkx::OBJECTIVE_FAILED ) );
static_assert( jkx::ObjectiveState( 0, jkx::OBJECTIVE_SHOW ) == 1 );
static_assert( jkx::ObjectiveState( 1, jkx::OBJECTIVE_SUCCEED ) == 3 );
static_assert( jkx::ObjectiveState( 3, jkx::OBJECTIVE_HIDE ) == 2 );
static_assert( jkx::ObjectiveState( 2, jkx::OBJECTIVE_SHOW ) == 1 );
static_assert( jkx::ObjectiveState( 3, jkx::OBJECTIVE_FAIL ) == 5 );
static_assert( jkx::ObjectiveState( 5, jkx::OBJECTIVE_SUCCEED_SILENT ) == 3 );
static_assert( jkx::ObjectiveState( 4, jkx::OBJECTIVE_SUCCEED_SILENT ) == 2 );
static_assert( jkx::ObjectiveState( 5, jkx::OBJECTIVE_SHOW ) == 1 );

#include "src/game/jkx/movement/Water.h"
static_assert( jkx::WaterEvents( jkx::gameVariant_t::JK2SP, 0, 3, true, 60000, false ).head == jkx::waterCue_t::NONE );
static_assert( jkx::WaterEvents( jkx::gameVariant_t::JK2SP, 3, 0, false, 40000, false ).head ==
			   jkx::waterCue_t::LEAVE );
static_assert( jkx::WaterEvents( jkx::gameVariant_t::JK3SP, 3, 0, false, 40001, true ).surface ==
			   jkx::waterCue_t::LEAVE );
static_assert( jkx::WaterEvents( jkx::gameVariant_t::JK3SP, 3, 0, false, 40001, true ).head == jkx::waterCue_t::CLEAR );
static_assert( !jkx::WaterEvents( jkx::gameVariant_t::JK2MP, 0, 3, false, 40001, false ).impactSplash );
static_assert( jkx::WaterEvents( jkx::gameVariant_t::JK2MP, 3, 2, false, 0, false ).head == jkx::waterCue_t::CLEAR );
static_assert( !jkx::WaterEvents( jkx::gameVariant_t::JK3MP, 0, 1, false, 40000, false ).impactSplash );
static_assert( jkx::WaterEvents( jkx::gameVariant_t::JK3MP, 0, 1, false, 40001, false ).impactSplash );
static_assert( !jkx::WaterEvents( jkx::gameVariant_t::JK3MP, 1, 3, false, 40001, false ).impactSplash );
static_assert( jkx::WaterCue( jkx::waterCue_t::UNDER, true )[ 0 ] == 'm' );

#include "src/game/jkx/jk3sp/vehicle/Movement.h"

static_assert( jkx::BoardingDurationJK3( true, 1300 ) == 910 );
static_assert( jkx::BoardingDurationJK3( false, 1150 ) == 460 );
static_assert( jkx::BoardingAnimJK3( true, 0.5f )[ 14 ] == 'R' );
static_assert( jkx::BoardingAnimJK3( true, -0.5f )[ 14 ] == 'L' );
static_assert( jkx::BoardingAnimJK3( true, 0.49f )[ 14 ] == 'B' );
static_assert( jkx::SpeederImpact( 79, 1, 0, 1, false ) == 0 );
static_assert( jkx::SpeederImpact( 80, 1, 0, 1, false ) == 80 );
static_assert( jkx::SpeederImpact( 3600, 1, 0, 120, false ) > 29.99f );
static_assert( jkx::SpeederImpact( 800, 0.125f, 1, 1, false ) == 10 );
static_assert( jkx::SpeederImpact( 800, 0.125f, 1, 1, true ) == 500 );
static_assert( jkx::CanStrafeRam( 299, 401 ) );
static_assert( !jkx::CanStrafeRam( 300, 900 ) );
static_assert( !jkx::CanStrafeRam( 100, 400 ) );
static_assert( jkx::PilotFlankSpeed( 1000, false, 500, 125, 1 ) == 700 );
static_assert( jkx::PilotFlankSpeed( 1000, false, 500, 125, -0.5f ) == 350 );
static_assert( jkx::PilotFlankSpeed( 1000, true, 1000, 125, -1 ) == 1350 );
static_assert( jkx::CanJumpToEnemyVeh( 69, 49, 201, 300, 127, 0.3f, 0.21f ) );
static_assert( jkx::CanJumpToEnemyVeh( 60, -49, 120, 110, -127, -0.3f, 1 ) );
static_assert( !jkx::CanJumpToEnemyVeh( 70, 0, 200, 200, 1, 1, 1 ) );
static_assert( !jkx::CanJumpToEnemyVeh( 60, 50, 200, 200, 1, 1, 1 ) );
static_assert( !jkx::CanJumpToEnemyVeh( 60, 0, 100, 100, 1, 1, 1 ) );
static_assert( !jkx::CanJumpToEnemyVeh( 60, 0, 200, 300, 1, 1, 1 ) );
static_assert( !jkx::CanJumpToEnemyVeh( 60, 0, 200, 200, -1, 1, 1 ) );
static_assert( !jkx::CanJumpToEnemyVeh( 60, 0, 200, 200, 1, 0.2f, 1 ) );
static_assert( !jkx::CanJumpToEnemyVeh( 60, 0, 200, 200, 1, 1, 0.2f ) );
static_assert( jkx::CanLeadPack( 9 ) && !jkx::CanLeadPack( 10 ) );
static_assert( jkx::JoinAnimalPack( 639999 ) && !jkx::JoinAnimalPack( 640000 ) );
static_assert( !jkx::LeaveAnimalPack( 1000000 ) && jkx::LeaveAnimalPack( 1000001 ) );
static_assert( jkx::AnimalReaction( 99, 100, 200, 300 ) == jkx::animalReaction_t::APPROACH );
static_assert( jkx::AnimalReaction( 100, 100, 200, 300 ) == jkx::animalReaction_t::STOP );
static_assert( jkx::AnimalReaction( 200, 100, 200, 300 ) == jkx::animalReaction_t::FLEE );
static_assert( jkx::AnimalReaction( 300, 100, 200, 300 ) == jkx::animalReaction_t::NORMAL );
static_assert( jkx::PilotHoldDirection( 100, 0, true ) == 600 );
static_assert( jkx::PilotHoldDirection( 599, 600, true ) == 600 );
static_assert( jkx::PilotHoldDirection( 599, 600, false ) == 600 );
static_assert( jkx::PilotHoldDirection( 600, 600, false ) == 0 );
static_assert( jkx::PilotHoldDirection( 600, 600, true ) == 1100 );
static_assert( jkx::PilotAttack( 2000, 1 ) == jkx::pilotAttack_t::NONE );
static_assert( jkx::PilotAttack( 100, 0.95f ) == jkx::pilotAttack_t::NONE );
static_assert( jkx::PilotAttack( 100, 0.96f ) == jkx::pilotAttack_t::FORWARD );
static_assert( jkx::PilotAttack( 100, -0.60f ) == jkx::pilotAttack_t::NONE );
static_assert( jkx::PilotAttack( 100, 0.60f ) == jkx::pilotAttack_t::NONE );
static_assert( jkx::PilotAttack( 100, 0.20f ) == jkx::pilotAttack_t::AIM_SIDE );
static_assert( jkx::PilotAttack( 100, -0.20f ) == jkx::pilotAttack_t::AIM_SIDE );
static_assert( jkx::PilotAttack( 100, -0.19f ) == jkx::pilotAttack_t::FIRE_SIDE );
static_assert( jkx::VehicleBankRoll( 0, 300, 900, 45, false ) == -25 );
static_assert( jkx::VehicleBankRoll( 5, -300, 900, 45, false ) == 30 );
static_assert( jkx::VehicleBankRoll( 0, 300, 900, 45, true ) == -45 );
static_assert( jkx::VehicleBankRoll( 0, -300, 1500, 45, false ) == 15 );
static_assert( jkx::StartSlideBrake( 501, 500, false, -1, -26 ) );
static_assert( !jkx::StartSlideBrake( 500, 500, false, -1, 26 ) );
static_assert( !jkx::StartSlideBrake( 501, 500, false, -1, 25 ) );
static_assert( !jkx::StartSlideBrake( 501, 500, true, -1, 26 ) );
static_assert( !jkx::StartSlideBrake( 501, 500, false, 0, -26 ) );
static_assert( jkx::PilotFollowSpeed( 192, 96, 0, 0.75f ) == 0 );
static_assert( jkx::PilotFollowSpeed( 150, 96, -50, 0.75f ) == 0 );
static_assert( jkx::PilotFollowSpeed( 192, 96, 300, 0.75f ) == 150 );
static_assert( jkx::PilotFollowSpeed( 342, 96, 300, 0.75f ) == 350 );
static_assert( jkx::PilotBrakeForTurn( -1, false, false, false, false, false ) );
static_assert( !jkx::PilotBrakeForTurn( 0, false, false, false, false, false ) );
static_assert( !jkx::PilotBrakeForTurn( -1, true, false, false, false, false ) );
static_assert( !jkx::PilotBrakeForTurn( -1, false, true, false, false, false ) );
static_assert( !jkx::PilotBrakeForTurn( -1, false, false, true, false, false ) );
static_assert( !jkx::PilotBrakeForTurn( -1, false, false, false, true, false ) );
static_assert( !jkx::PilotBrakeForTurn( -1, false, false, false, false, true ) );
static_assert( !jkx::PilotAccelerate( 500, 60, 1, false ) );
static_assert( jkx::PilotAccelerate( 499, 0, 1, false ) );
static_assert( !jkx::PilotAccelerate( 499, 0, 1, true ) );
static_assert( !jkx::PilotAccelerate( 1000, 20, 0, true ) );
static_assert( jkx::PilotAccelerate( 1001, 0, 0, true ) );
static_assert( !jkx::PilotTurbo( 3000, 21 ) && jkx::PilotTurbo( 3001, 21 ) );
static_assert( jkx::VehicleSpeedJK3( 0, 127, 20, 10, 0, -150, 900 ) == 20 );
static_assert( jkx::VehicleSpeedJK3( 899, 127, 20, 10, 0, -150, 900 ) == 900 );
static_assert( jkx::VehicleSpeedJK3( 40, -127, 20, 10, 0, -150, 900 ) == 20 );
static_assert( jkx::VehicleSpeedJK3( 0, -127, 20, 10, 0, -150, 900 ) == -10 );
static_assert( jkx::VehicleSpeedJK3( -149, -127, 20, 10, 0, -150, 900 ) == -150 );
static_assert( jkx::VehicleSpeedJK3( -4, 0, 20, 10, 0, -150, 900 ) == 0 );
static_assert( !jkx::VehicleTurboReadyJK3( 9000, 1000, 8000, 2000, 1900 ) );
static_assert( jkx::VehicleTurboReadyJK3( 9001, 1000, 8000, 2000, 1900 ) );

static_assert( jkx::ATSTMuzzle( 640 * 640, false, false, true ) == 1 );
static_assert( jkx::ATSTMuzzle( 641 * 641, false, false, false ) == 0 );
static_assert( jkx::ATSTMuzzle( 641 * 641, false, true, false ) == 4 );
static_assert( jkx::ATSTMuzzle( 641 * 641, true, false, true ) == 3 );
static_assert( jkx::ATSTMuzzle( 641 * 641, true, true, true ) == 4 );
static_assert( jkx::GameVariant( jkx::EffectiveTitle( jkx::GAME_JK2, jkx::GAME_JK3 ), false ) ==
			   jkx::gameVariant_t::JK3SP );
static_assert( jkx::GameVariant( jkx::EffectiveTitle( jkx::GAME_JK3, jkx::TITLE_UNSET ), true ) ==
			   jkx::gameVariant_t::JK3MP );
static_assert( jkx::GameVariant( jkx::EffectiveTitle( jkx::GAME_JK3, jkx::GAME_JK2 ), false ) ==
			   jkx::gameVariant_t::JK2SP );
static_assert( jkx::GameVariant( jkx::EffectiveTitle( jkx::GAME_JK3, jkx::GAME_JK2 ), true ) ==
			   jkx::gameVariant_t::JK2MP );
static_assert( jkx::GameVariant( jkx::EffectiveTitle( jkx::TITLE_UNSET, jkx::GAME_JK3 ), true ) ==
			   jkx::gameVariant_t::NONE );
#include "V1TransferTest.inl"
#include "V2HullTest.inl"
#include "V2ImpactSPTest.inl"
#include "V2ImpactMPTest.inl"
#include "V3DriverTest.inl"
#include "V3HatchTest.inl"
#include "V3WalkerTest.inl"
#include "V4MoveTest.inl"
#include "V4PoseTest.inl"
#include "V4FireTest.inl"
#include "V5HoverTest.inl"
#include "V5SpeederTest.inl"
#include "V5AnimalTest.inl"
#include "V5ArenaTest.inl"
#include "V6SPTest.inl"
#include "V6MPTest.inl"
#include "V6HullTest.inl"
#include "V7VolleyTest.inl"
#include "V7RiderTest.inl"
#include "V7MineTest.inl"
#include "V7ArenaTest.inl"
#include "V8ArenaTest.inl"
#include "V9CampaignTest.inl"
#include "V9ArenaTest.inl"
#include "V9PoseTest.inl"
#include "V9HyperspaceTest.inl"

static_assert( jkx::CanBoardDriverSeat( 0, true, 1, 1, false ) );
static_assert( !jkx::CanBoardDriverSeat( 1, true, 1, 1, false ) );
static_assert( !jkx::CanBoardDriverSeat( 0, false, 1, 1, false ) );
static_assert( !jkx::CanBoardDriverSeat( 0, true, 0, 1, false ) );
static_assert( !jkx::CanBoardDriverSeat( 0, true, 1, 0, false ) );
static_assert( !jkx::CanBoardDriverSeat( 0, true, 1, 1, true ) );
static_assert( jkx::CanResolveMountMP( 42, 0, 42, 0, true, false, true, false ) );
static_assert( !jkx::CanResolveMountMP( 0, 2, 0, 2, true, false, true, false ) );
static_assert( !jkx::CanResolveMountMP( 42, 2, 43, 2, true, false, true, false ) );
static_assert( !jkx::CanResolveMountMP( 42, 2, 42, 3, true, false, true, false ) );
static_assert( !jkx::CanResolveMountMP( 42, 2, 42, 2, false, false, true, false ) );
static_assert( !jkx::CanResolveMountMP( 42, 2, 42, 2, true, true, true, false ) );
static_assert( !jkx::CanResolveMountMP( 42, 2, 42, 2, true, false, false, false ) );
static_assert( !jkx::CanResolveMountMP( 42, 2, 42, 2, true, false, true, true ) );
static_assert( jkx::ReboardBlockedJK3( false, false, 999, 1000 ) );
static_assert( !jkx::ReboardBlockedJK3( false, false, 1000, 1000 ) );
static_assert( !jkx::ReboardBlockedJK3( true, false, 999, 1000 ) );
static_assert( !jkx::ReboardBlockedJK3( false, true, 999, 1000 ) );

#include "src/game/jkx/jk3sp/force/Policy.h"
#include "src/game/jkx/jk3/movement/Landing.h"
static_assert( !jkx::FootstepEffect( 1, true ) && jkx::FootstepEffect( 2, true ) );
static_assert( !jkx::FootstepEffect( 4, false ) );
static_assert( !jkx::FootstepMark( 2, true ) && jkx::FootstepMark( 3, true ) );
static_assert( !jkx::FootstepMark( 3, false ) && jkx::FootstepMark( 4, false ) );
static_assert( !jkx::CrashLandEffect( jkx::GAME_JK2, false, -500.0f ) );
static_assert( !jkx::CrashLandEffect( jkx::GAME_JK3, true, -500.0f ) );
static_assert( !jkx::CrashLandEffect( jkx::GAME_JK3, false, -299.99f ) );
static_assert( jkx::CrashLandEffect( jkx::GAME_JK3, false, -300.0f ) );
static_assert( jkx::CrashLandEffect( jkx::GAME_JK3, false, 300.0f ) );
#include "src/game/jkx/movement/Movement.h"
#include "src/game/jkx/movement/Wall.h"
static_assert( jkx::WallRunSpeed( -1 ) == 100 && jkx::WallRunSpeed( 0 ) == 175 && jkx::WallRunSpeed( 1 ) == 250 );
static_assert( jkx::WallJumpContactMP( false, true, true, 0, -0.1f ) );
static_assert( !jkx::WallJumpContactMP( true, true, false, 0.7f, 0 ) );
static_assert( jkx::WallJumpContactMP( true, true, false, 0.8f, 0.4f ) );
static_assert( !jkx::WallJumpContactMP( true, true, false, 0.8f, 0.41f ) );
static_assert( jkx::WallJumpContactMP( true, false, false, 0.8f, 0.41f ) );
static_assert( jkx::WallRunSurfaceJK3( 0 ) && jkx::WallRunSurfaceJK3( 0.4f ) );
static_assert( !jkx::WallRunSurfaceJK3( -0.01f ) && !jkx::WallRunSurfaceJK3( 0.401f ) );
static_assert( !jkx::WallRunBlockedJK3( 1, -1 ) && !jkx::WallRunBlockedJK3( 0, -0.998f ) );
static_assert( jkx::WallRunBlockedJK3( 0.99f, -0.999f ) );

#include "src/game/jkx/common/movement/Contacts.h"
#include "src/game/jkx/movement/Impact.h"

static_assert( !jkx::ClientImpactAllowed( jkx::gameVariant_t::NONE, 500, 101 ) );
static_assert( !jkx::ClientImpactAllowed( jkx::gameVariant_t::JK2MP, 500, 101 ) );
static_assert( !jkx::ClientImpactAllowed( jkx::gameVariant_t::JK2SP, 500, 100 ) );
static_assert( !jkx::ClientImpactAllowed( jkx::gameVariant_t::JK3MP, 99, 101 ) );
static_assert( jkx::ClientImpactAllowed( jkx::gameVariant_t::JK3MP, 100, 101 ) );
static_assert( jkx::EasyBreakBrush( jkx::gameVariant_t::JK2SP, false, false, 4, 20 ) );
static_assert( !jkx::EasyBreakBrush( jkx::gameVariant_t::JK3SP, false, false, 4, 10 ) );
static_assert( jkx::EasyBreakBrush( jkx::gameVariant_t::JK3SP, false, false, 8, 20 ) );
static_assert( jkx::EasyBreakBrush( jkx::gameVariant_t::JK3MP, false, false, 0, 10 ) );
static_assert( !jkx::EasyBreakBrush( jkx::gameVariant_t::JK3MP, false, false, 0, 11 ) );
static_assert( jkx::ClientImpactMagnitude( jkx::gameVariant_t::JK3MP, 250, true ) == 500 );
static_assert( jkx::ClientImpactMagnitude( jkx::gameVariant_t::JK3SP, 250, true ) == 100 );
static_assert( jkx::SaberObjectImpact( jkx::gameVariant_t::JK3MP, 500, 1, false, 1 ) == 0 );
static_assert( jkx::SaberObjectImpact( jkx::gameVariant_t::JK2MP, 400, 1, false, 0 ) == 0 );
static_assert( jkx::SaberObjectImpact( jkx::gameVariant_t::JK2MP, 500, 1, false, 0 ) == 10 );
static_assert( jkx::SaberObjectImpact( jkx::gameVariant_t::JK2MP, 400, 1, false, 1 ) == 8 );
static_assert( jkx::SaberObjectImpact( jkx::gameVariant_t::JK2MP, 400, 1, true, 1 ) == 2 );
static_assert( jkx::SaberObjectImpact( jkx::gameVariant_t::JK2MP, 500, 0.19f, false, 1 ) == 0 );
static_assert( jkx::ImpactForce( jkx::gameVariant_t::JK2SP, 99, 1, false ) == 0 );
static_assert( jkx::ImpactForce( jkx::gameVariant_t::JK2SP, 300, 0.19f, false ) == 0 );
static_assert( jkx::ImpactForce( jkx::gameVariant_t::JK2SP, 300, 1, true ) == 2 );
static_assert( jkx::ImpactForce( jkx::gameVariant_t::JK3SP, 300, 1, true ) < 2 );
static_assert( jkx::ImpactInjury( jkx::gameVariant_t::JK3MP, 800, 4, false, true, 0, 0 ) == 0 );
static_assert( jkx::ImpactInjury( jkx::gameVariant_t::JK2SP, 800, 4, false, true, 100, 101 ) == 0 );
static_assert( jkx::ImpactInjury( jkx::gameVariant_t::JK3SP, 800, 8, false, true, 100, 101 ) == 9 );
static_assert( jkx::ImpactInjury( jkx::gameVariant_t::JK3SP, 800, 8, false, false, 0, 0 ) == 8 );
static_assert( jkx::ImpactInjury( jkx::gameVariant_t::JK2SP, 700, 0, true, false, 0, 0 ) == 4 );

#include "src/game/jkx/sp/Commands.h"
#include "src/game/jkx/sp/Look.h"
static_assert( jkx::LookItemRating( 128, 1, true ) > jkx::LookItemRating( 64, 1, false ) );
static_assert( jkx::LookItemRating( 128, -1, false ) < 0 && jkx::LookItemRating( 256, 1, true ) == 0 );
static_assert( jkx::LookAtCorpse( false, false, true ) && !jkx::LookAtCorpse( true, false, true ) );
static_assert( !jkx::LookAtCorpse( false, true, false ) && !jkx::LookAtCorpse( true, true, false ) );
static_assert( jkx::LookAtHealth( false, true, 50, 100 ) && !jkx::LookAtHealth( true, true, 50, 100 ) );
static_assert( !jkx::LookAtHealth( false, false, 100, 100 ) );
static_assert( jkx::LookTorsoAngle( 0, 10 ) == 10 && jkx::LookTorsoAngle( 2, 10 ) == 6 );
#include "src/game/jkx/sp/Lean.h"

static_assert( jkx::AccelerationMP( false ) == 10.0f && jkx::AccelerationMP( true ) == 1.0f );
static_assert( jkx::GroundDragMP( false, true, false, 6, 1 ) == 6 );
static_assert( jkx::GroundDragMP( true, true, false, 6, 1 ) == 0 );
static_assert( jkx::GroundDragMP( true, true, true, 6, 1 ) == 7 );
static_assert( jkx::GroundDragMP( false, false, true, 6, 1 ) == 7 );

static_assert( jkx::BotClip( jkx::gameVariant_t::JK2MP, true, false ) == jkx::botClip_t::Bot );
static_assert( jkx::BotClip( jkx::gameVariant_t::JK3MP, true, false ) == jkx::botClip_t::Monster );
static_assert( jkx::BotClip( jkx::gameVariant_t::JK2MP, false, false ) == jkx::botClip_t::None );
static_assert( jkx::BotClip( jkx::gameVariant_t::JK3MP, false, false ) == jkx::botClip_t::None );
static_assert( jkx::BotClip( jkx::gameVariant_t::JK2MP, true, true ) == jkx::botClip_t::None );
static_assert( jkx::BotClip( jkx::gameVariant_t::JK3MP, true, true ) == jkx::botClip_t::None );
static_assert( jkx::BotClip( jkx::gameVariant_t::JK2SP, true, false ) == jkx::botClip_t::None );
static_assert( jkx::BotClip( jkx::gameVariant_t::JK3SP, true, false ) == jkx::botClip_t::None );
static_assert( jkx::BotClip( jkx::gameVariant_t::NONE, true, false ) == jkx::botClip_t::None );

constexpr bool CheckCampaignControl( ) {
	const jkx::gameVariant_t campaigns[] = { jkx::gameVariant_t::JK2SP, jkx::gameVariant_t::JK3SP };
	for ( jkx::gameVariant_t variant : campaigns ) {
		const jkx::campaignControl_t scripted = jkx::CampaignControl( variant, 1, true, 100, 100, 99 );
		const jkx::campaignControl_t grip	  = jkx::CampaignControl( variant, 1, false, 100, 101, 100 );
		const jkx::campaignControl_t both	  = jkx::CampaignControl( variant, 1, true, 100, 101, 101 );
		if ( !scripted.Locked( ) || scripted.held || !grip.Locked( ) || grip.scripted || !both.held || !both.scripted ||
			 jkx::CampaignControl( variant, 0, true, 100, 101, 101 ).Locked( ) ||
			 jkx::CampaignControl( variant, 1, false, 101, 101, 101 ).Locked( ) ) {
			return false;
		}
	}
	return !jkx::CampaignControl( jkx::gameVariant_t::JK2SP, 1, false, 100, 0, 101 ).Locked( ) &&
		   jkx::CampaignControl( jkx::gameVariant_t::JK3SP, 1, false, 100, 0, 101 ).held &&
		   !jkx::CampaignControl( jkx::gameVariant_t::JK2MP, 1, true, 100, 101, 101 ).Locked( ) &&
		   !jkx::CampaignControl( jkx::gameVariant_t::JK3MP, 1, true, 100, 101, 101 ).Locked( );
}

#include "src/game/jkx/sp/UserInfo.h"
static_assert( jkx::CampaignHandicap( -1 ) == 100 && jkx::CampaignHandicap( 0 ) == 100 );
static_assert( jkx::CampaignHandicap( 1 ) == 1 && jkx::CampaignHandicap( 100 ) == 100 );
static_assert( jkx::CampaignHandicap( 101 ) == 100 );
static_assert( jkx::CampaignSpawnHealth( 17, false, false, 0 ) == 17 );
static_assert( jkx::CampaignSpawnHealth( 73, false, true, 21 ) == 21 );
static_assert( jkx::CampaignSpawnHealth( 73, true, true, 21 ) == 73 );

static_assert( CheckCampaignControl( ) );
static_assert( jkx::SpawnCommandSP( 0, true ) == jkx::spawnCommand_t::Keep );
static_assert( jkx::SpawnCommandSP( -1, false ) == jkx::spawnCommand_t::Keep );
static_assert( jkx::SpawnCommandSP( 1, true ) == jkx::spawnCommand_t::Block );
static_assert( jkx::SpawnCommandSP( 1, false ) == jkx::spawnCommand_t::Release );
static_assert( jkx::DisruptorUnzoomSP( true, 0, false ) );
static_assert( !jkx::DisruptorUnzoomSP( true, -127, false ) );
static_assert( !jkx::DisruptorUnzoomSP( true, 0, true ) );
static_assert( jkx::DisruptorUnzoomSP( false, 1, true ) );
static_assert( !jkx::DisruptorUnzoomSP( false, 0, false ) );
static_assert( jkx::DisruptorToggleSP( false, 0, true, false ) );
static_assert( !jkx::DisruptorToggleSP( true, 0, true, false ) );
static_assert( jkx::DisruptorToggleSP( true, -1, true, false ) );
static_assert( !jkx::DisruptorToggleSP( false, 0, true, true ) );
static_assert( !jkx::DisruptorToggleSP( false, 0, false, false ) );

constexpr bool CheckCampaignLean( ) {
	using jkx::gameVariant_t;
	const gameVariant_t campaigns[] = { gameVariant_t::JK2SP, gameVariant_t::JK3SP };
	for ( gameVariant_t variant : campaigns ) {
		if ( jkx::LeanOffset( variant, 0, false, true, -127, 0, -127 ) != -4 ||
			 jkx::LeanOffset( variant, 31, false, true, 127, 0, 0 ) != 32 ||
			 jkx::LeanOffset( variant, -32, false, true, 127, 0, 0 ) != -28 ||
			 jkx::LeanOffset( variant, 3, false, false, 127, 0, 0 ) ||
			 jkx::LeanOffset( variant, -8, false, true, 127, 0, 1 ) != -4 ||
			 jkx::LeanOffset( variant, 8, false, true, 127, 1, 0 ) != 4 ||
			 jkx::LeanOffset( variant, 0, true, true, 127, 0, 0 ) ) {
			return false;
		}
	}
	return jkx::LeanOffset( gameVariant_t::JK2SP, 24, false, true, 0, 0, 0 ) == 20 &&
		   jkx::LeanOffset( gameVariant_t::JK3SP, 24, false, true, 0, 0, 0 ) == 24 &&
		   !jkx::LeanOffset( gameVariant_t::JK2MP, 0, false, true, 127, 0, 0 ) &&
		   !jkx::LeanOffset( gameVariant_t::JK3MP, 0, false, true, 127, 0, 0 );
}

static_assert( CheckCampaignLean( ) );
static_assert( jkx::OkayToLeanJK3( true, false, false, false, false, false ) );
static_assert( jkx::OkayToLeanJK3( true, true, true, false, false, false ) );
static_assert( !jkx::OkayToLeanJK3( true, false, true, false, false, false ) );
static_assert( !jkx::OkayToLeanJK3( false, true, false, false, false, false ) );
static_assert( !jkx::OkayToLeanJK3( true, true, false, true, false, false ) );
static_assert( !jkx::OkayToLeanJK3( true, true, false, false, true, false ) );
static_assert( !jkx::OkayToLeanJK3( true, true, false, false, false, true ) );
static_assert( jkx::LeanDodgeTimeJK3( 50, false, true ) == 250 );
static_assert( jkx::LeanDodgeTimeJK3( 50, true, false ) == 100 );
static_assert( jkx::LeanDodgeTimeJK3( 200, false, true ) == 200 );
static_assert( jkx::LeanDirectionJK3( -1, 1 )[ 1 ] == 'L' && jkx::LeanDirectionJK3( 1, -1 )[ 0 ] == 'B' );

constexpr bool CheckMovementContacts( ) {
	jkx::movementContacts_t contacts = { };
	if ( contacts.AddTouchEnt( 1022, 1022 ) ) {
		return false;
	}
	for ( int i = 0; i < 32; ++i ) {
		if ( !contacts.AddTouchEnt( i, 1022 ) || contacts.AddTouchEnt( 0, 1022 ) || contacts.touchEnts[ i ] != i ) {
			return false;
		}
	}
	if ( contacts.AddTouchEnt( 32, 1022 ) ) {
		return false;
	}
	contacts.numTouch = 0;
	return contacts.AddTouchEnt( 0, 1022 );
}

static_assert( CheckMovementContacts( ) );
static_assert( jkx::ZeroGravityFlight( jkx::gameVariant_t::JK2SP, true ) );
static_assert( jkx::ZeroGravityFlight( jkx::gameVariant_t::JK3SP, true ) );
static_assert( !jkx::ZeroGravityFlight( jkx::gameVariant_t::JK3SP, false ) );
static_assert( !jkx::ZeroGravityFlight( jkx::gameVariant_t::JK2MP, true ) );
static_assert( !jkx::ZeroGravityFlight( jkx::gameVariant_t::JK3MP, true ) );
static_assert( jkx::DepartureHeightSP( true, 432.0f, 0.0f ) == 432.0f );
static_assert( jkx::DepartureHeightSP( true, -64.0f, 0.0f ) == -64.0f );
static_assert( jkx::DepartureHeightSP( false, 432.0f, 600.0f ) == 600.0f );
static_assert( !jkx::CheckPushOff( 9, false ) && !jkx::CheckPushOff( 127, true ) && jkx::CheckPushOff( 10, false ) );
static_assert( jkx::PushOffSpeed( 0.99f ) == 112 && jkx::PushOffSpeed( 1 ) == 0 );
static_assert( jkx::SolidProbeCount( jkx::gameVariant_t::JK2SP ) == 0 );
static_assert( jkx::SolidProbeCount( jkx::gameVariant_t::JK3SP ) == 0 );
static_assert( jkx::SolidProbeCount( jkx::gameVariant_t::JK2MP ) == 27 );
static_assert( jkx::SolidProbeCount( jkx::gameVariant_t::JK3MP ) == 27 );

constexpr bool CheckUseSP( ) {
	const jkx::useCommand_t tap		 = jkx::UseSP( 0, 16, true );
	const jkx::useCommand_t released = jkx::UseSP( tap.remaining, 90, false );
	const jkx::useCommand_t early	 = jkx::UseSP( released.remaining, 159, true );
	const jkx::useCommand_t repeat	 = jkx::UseSP( early.remaining, 1, true );
	return tap.emit && tap.remaining == 250 && !released.emit && released.remaining == 160 && !early.emit &&
		   early.remaining == 1 && repeat.emit && repeat.remaining == 250 &&
		   jkx::UseSP( 250, 300, true ).remaining == 50 && !jkx::UseSP( 1, 16, false ).emit &&
		   !jkx::UseSP( 0, 16, false ).remaining;
}

static_assert( CheckUseSP( ) );

constexpr bool CheckProbeOrder( ) {
	int index = 0;
	for ( int x = -1; x <= 1; ++x ) {
		for ( int y = -1; y <= 1; ++y ) {
			for ( int z = -1; z <= 1; ++z ) {
				if ( jkx::SolidProbeOffset( index, 0 ) != x || jkx::SolidProbeOffset( index, 1 ) != y ||
					 jkx::SolidProbeOffset( index, 2 ) != z ) {
					return false;
				}
				++index;
			}
		}
	}
	return index == 27;
}

static_assert( CheckProbeOrder( ) );
static_assert( jkx::HullHeight( false ) == 64 && jkx::ViewHeight( false ) == 60 );
static_assert( jkx::HullHeight( true ) == 40 && jkx::ViewHeight( true ) == 36 );
static_assert( jkx::PlayerHalfWidth( jkx::gameVariant_t::JK2MP, 17 ) == 15 );
static_assert( jkx::PlayerHalfWidth( jkx::gameVariant_t::JK3MP, 17 ) == 15 );
static_assert( jkx::PlayerHalfWidth( jkx::gameVariant_t::JK2SP, 17 ) == 16 );
static_assert( jkx::PlayerHalfWidth( jkx::gameVariant_t::JK3SP, 17 ) == 16 );
static_assert( jkx::PlayerHalfWidth( jkx::gameVariant_t::NONE, 17 ) == 17 );
static_assert( jkx::DeadHeight( jkx::gameVariant_t::JK3MP, 20 ) == 16 );
static_assert( jkx::DeadViewHeight( jkx::gameVariant_t::JK2MP, 10 ) == 8 );
static_assert( jkx::DeadHeight( jkx::gameVariant_t::JK2SP, 20 ) == 20 );
static_assert( jkx::DeadViewHeight( jkx::gameVariant_t::NONE, 10 ) == 10 );
static_assert( jkx::CrouchedJump( jkx::gameVariant_t::JK2SP, jkx::playerPosture_t::Free, false ) );
static_assert( jkx::CrouchedJump( jkx::gameVariant_t::JK3SP, jkx::playerPosture_t::Free, false ) );
static_assert( jkx::CrouchedJump( jkx::gameVariant_t::JK2MP, jkx::playerPosture_t::Free, false ) );
static_assert( jkx::CrouchedJump( jkx::gameVariant_t::JK3MP, jkx::playerPosture_t::Free, false ) );
static_assert( !jkx::CrouchedJump( jkx::gameVariant_t::JK3SP, jkx::playerPosture_t::Free, true ) );
static_assert( !jkx::CrouchedJump( jkx::gameVariant_t::JK3SP, jkx::playerPosture_t::Rising, false ) );
static_assert( !jkx::CrouchedJump( jkx::gameVariant_t::JK2MP, jkx::playerPosture_t::Down, false ) );
static_assert( !jkx::CrouchedJump( jkx::gameVariant_t::JK3MP, jkx::playerPosture_t::Rolling, false ) );
static_assert( !jkx::CrouchedJump( jkx::gameVariant_t::NONE, jkx::playerPosture_t::Free, false ) );
static_assert( jkx::CheckStandingHull( jkx::gameVariant_t::JK2MP, false ) );
static_assert( jkx::CheckStandingHull( jkx::gameVariant_t::JK3MP, false ) );
static_assert( !jkx::CheckStandingHull( jkx::gameVariant_t::JK2SP, false ) );
static_assert( jkx::CheckStandingHull( jkx::gameVariant_t::JK3SP, true ) );
static_assert( !jkx::CheckStandingHull( jkx::gameVariant_t::NONE, false ) );
static_assert( jkx::SpectatorSpeed( jkx::gameVariant_t::NONE, 450 ) == 450 );
static_assert( jkx::SpectatorSpeed( jkx::gameVariant_t::JK2SP, 450 ) == 450 );
static_assert( jkx::SpectatorSpeed( jkx::gameVariant_t::JK2MP, 450 ) == 400 );
static_assert( jkx::SpectatorSpeed( jkx::gameVariant_t::JK3MP, 450 ) == 400 );
static constexpr jkx::flightMP_t spectatorJK2{ false, false };
static constexpr jkx::flightMP_t spectatorJK3{ true, false };
static constexpr jkx::flightMP_t floatingJK3{ true, true };
static_assert( spectatorJK2.CanMove( true ) && floatingJK3.CanMove( true ) );
static_assert( !spectatorJK3.CanMove( true ) && spectatorJK3.CanMove( false ) );
static_assert( spectatorJK2.KeepVertical( ) && !spectatorJK3.KeepVertical( ) && floatingJK3.KeepVertical( ) );
static_assert( spectatorJK2.Drag( ) == 5 && spectatorJK3.Drag( ) == 5 && floatingJK3.Drag( ) == 0.1f );
static_assert( spectatorJK2.PureVertical( 400, 127 ) == 0 && spectatorJK3.PureVertical( 400, -127 ) == -400 );
static_assert( spectatorJK2.Scale( 2, true ) == 2 && spectatorJK3.Scale( 2, true ) == 20 );
static_assert( spectatorJK3.Scale( 2, false ) == 2 && spectatorJK3.Scale( 0, true ) == 0 );
static_assert( floatingJK3.Scale( 2, true ) == 0 && floatingJK3.PureVertical( 400, 127 ) == 0 );
static_assert( jkx::CheckFloatingHull( jkx::gameVariant_t::JK2MP, true, true ) );
static_assert( jkx::CheckFloatingHull( jkx::gameVariant_t::JK3MP, true, true ) );
static_assert( !jkx::CheckFloatingHull( jkx::gameVariant_t::JK2MP, true, false ) );
static_assert( !jkx::CheckFloatingHull( jkx::gameVariant_t::JK3MP, true, false ) );
static_assert( !jkx::CheckFloatingHull( jkx::gameVariant_t::JK3MP, false, true ) );
static_assert( !jkx::CheckFloatingHull( jkx::gameVariant_t::JK2SP, true, true ) );
static_assert( !jkx::CheckFloatingHull( jkx::gameVariant_t::JK3SP, true, true ) );
static_assert( !jkx::CheckFloatingHull( jkx::gameVariant_t::NONE, true, true ) );
static_assert( jkx::PostureCrouches( jkx::playerPosture_t::Down, false ) );
static_assert( !jkx::PostureCrouches( jkx::playerPosture_t::Rising, true ) );
static_assert( jkx::PostureCrouches( jkx::playerPosture_t::Free, true ) );
static_assert( !jkx::PostureCrouches( jkx::playerPosture_t::Free, false ) );
static_assert( jkx::PostureLowersEyes( jkx::playerPosture_t::Rising, false ) );
static_assert( jkx::PostureLowersEyes( jkx::playerPosture_t::Free, true ) );
static_assert( !jkx::PostureLowersEyes( jkx::playerPosture_t::Free, false ) );
static_assert( jkx::SpecialKnockdownJK3( 549, true, false ) && !jkx::SpecialKnockdownJK3( 550, true, false ) );
static_assert( jkx::SpecialKnockdownJK3( 299, false, true ) && !jkx::SpecialKnockdownJK3( 300, false, true ) );

#include "src/game/jkx/movement/Slope.h"
static_assert( jkx::FootSlopePose( 3.99f ) == 0 && jkx::FootSlopePose( -3.99f ) == 0 );
static_assert( jkx::FootSlopePose( 4.0f ) == 1 && jkx::FootSlopePose( -4.0f ) == 6 );
static_assert( jkx::FootSlopePose( 8.0f ) == 2 && jkx::FootSlopePose( -19.9f ) == 9 );
static_assert( jkx::FootSlopePose( 20.0f ) == 5 && jkx::FootSlopePose( -40.0f ) == 10 );
static_assert( jkx::AdjustStandAnimForSlope( 0, 5, 10, 0, false ).pose == 1 );
static_assert( jkx::AdjustStandAnimForSlope( 0, 10, 10, 0, true ).pose == 6 );
static_assert( jkx::AdjustStandAnimForSlope( 0, 5, 10, 0, false ).recalcTime == 110 );
static_assert( jkx::AdjustStandAnimForSlope( 1, 5, 110, 110, false ).pose == 1 );
static_assert( jkx::AdjustStandAnimForSlope( 1, 5, 111, 110, false ).pose == 5 );
static_assert( jkx::AdjustStandAnimForSlope( 1, 5, 110, 110, true ).pose == 5 );
static_assert( jkx::AdjustStandAnimForSlope( 1, 5, 111, 110, true ).pose == 2 );
static_assert( jkx::AdjustStandAnimForSlope( 7, 1, 111, 110, true ).pose == 6 );
static_assert( jkx::AdjustStandAnimForSlope( 3, 0, 110, 110, false ).pose == 0 );
static_assert( jkx::SlopeTransitionMP( true, 2500, true, false ) );
static_assert( !jkx::SlopeTransitionMP( false, 25, true, false ) );
static_assert( jkx::SlopeTransitionMP( false, 24.9f, true, false ) );
static_assert( !jkx::SlopeTransitionMP( true, 100, false, false ) );
static_assert( !jkx::SlopeTransitionMP( true, 100, true, true ) );
static_assert( jkx::LegsSlopeBackTransition( 2, 111, 110 ).pose == 1 );
static_assert( jkx::LegsSlopeBackTransition( 1, 120, 119 ).pose == 0 );
static_assert( jkx::LegsSlopeBackTransition( 4, 110, 110 ).pose == 4 );
static_assert( jkx::LegsSlopeBackTransition( 4, 111, 110 ).pose == 3 );
static_assert( jkx::LegsSlopeBackTransition( 9, 111, 110 ).recalcTime == 119 );
static_assert( jkx::LegsSlopeBackTransition( 6, 111, 110 ).pose == 0 );
#include "src/game/jkx/gamesys/Face.h"
static_assert( jkx::FaceLockedToWeapon( false, 1, true ) );
static_assert( !jkx::FaceLockedToWeapon( false, 0, true ) );
static_assert( !jkx::FaceLockedToWeapon( false, 100, false ) );
static_assert( !jkx::FaceLockedToWeapon( true, 100, true ) );
static_assert( jkx::FaceTalkLevel( 0.019f ) == 0 && jkx::FaceTalkLevel( 0.02f ) == 1 );
static_assert( jkx::FaceTalkLevel( 0.25f ) == 2 && jkx::FaceTalkLevel( 0.5f ) == 3 &&
			   jkx::FaceTalkLevel( 0.75f ) == 4 );
static_assert( jkx::FaceActive( -300, 300 ) && !jkx::FaceActive( -300, 301 ) && !jkx::FaceActive( 300, 300 ) );
static_assert( jkx::BlinkFraction( true, false, 40 ) == 0.5f && jkx::BlinkFraction( true, true, 26 ) == 1.0f );
static_assert( jkx::BlinkFraction( false, true, 0 ) == 1.0f && jkx::BlinkFraction( false, true, 80 ) == 0.0f );

#include "src/game/jkx/jk2mp/KickFlip.h"
#include "src/game/jkx/mp/Movement.h"
#include "src/game/jkx/mp/ZeroGravity.h"

static_assert( jkx::PushOffCommandMP( false, false, 9, false, false ) == jkx::pushOffMP_t::Reject );
static_assert( jkx::PushOffCommandMP( false, false, 10, false, false ) == jkx::pushOffMP_t::Push );
static_assert( jkx::PushOffCommandMP( false, true, 10, true, false ) == jkx::pushOffMP_t::ClearUp );
static_assert( jkx::PushOffCommandMP( true, true, 9, false, false ) == jkx::pushOffMP_t::Reject );
static_assert( jkx::PushOffCommandMP( true, false, 0, false, false ) == jkx::pushOffMP_t::Push );
static_assert( jkx::PushOffCommandMP( true, false, 0, true, false ) == jkx::pushOffMP_t::ClearUp );
static_assert( jkx::PushOffCommandMP( true, false, 0, false, true ) == jkx::pushOffMP_t::Reject );
static_assert( jkx::PushOffSpeedMP( 0.0f ) == 450 && jkx::PushOffSpeedMP( 1.0f ) == 450 );
static_assert( jkx::PushOffSpeedMP( 1.01f ) == 0 );
#include "src/game/jkx/mp/Animation.h"
#include "src/game/jkx/mp/Pose.h"
#include "src/game/jkx/mp/Roll.h"
#include "src/game/jkx/jk3mp/Knockdown.h"

constexpr bool AcademyRecovery( ) {
	using jkx::handExtend_t;
	handExtend_t hand  = handExtend_t::QuickKnockdown;
	int			 until = 1100;
	if ( jkx::UpdateKnockdownJK3MP( hand, until, 1100, 127, true ) || hand != handExtend_t::QuickKnockdown ||
		 jkx::UpdateKnockdownJK3MP( hand, until, 1101, 0, false ) || hand != handExtend_t::Knockdown ||
		 jkx::UpdateKnockdownJK3MP( hand, until, 5100, 0, false ) || hand != handExtend_t::Knockdown ||
		 jkx::UpdateKnockdownJK3MP( hand, until, 5101, 0, false ) || hand != handExtend_t::Getup || until != 6101 ) {
		return false;
	}
	hand = handExtend_t::Knockdown;
	if ( jkx::UpdateKnockdownJK3MP( hand, until, 6102, -127, false ) || hand != handExtend_t::ForceGetup ||
		 until != 6602 || jkx::UpdateKnockdownJK3MP( hand, until, 6603, 127, true ) || until ||
		 hand != handExtend_t::None ) {
		return false;
	}
	hand = handExtend_t::QuickKnockdown;
	return !jkx::UpdateKnockdownJK3MP( hand, until, 1, 127, true ) && hand == handExtend_t::None && !until &&
		   jkx::SpecialRollGetupMP( 1, 1 ) == jkx::jumpMove_t::None &&
		   !jkx::RollGetupClipMP( jkx::jumpMove_t::RollLeft, false ) &&
		   !jkx::RollGetupClipMP( jkx::jumpMove_t::AerialRight, true );
}

static_assert( AcademyRecovery( ) );
#include "src/game/jkx/jk3mp/Wall.h"

static_assert( jkx::RunUpJK3MP( 2, 1, true, 80 ) );
static_assert( !jkx::RunUpJK3MP( 2, 1, true, 81 ) );
static_assert( !jkx::RunUpJK3MP( 1, 1, true, 10 ) );
static_assert( !jkx::RunUpJK3MP( 3, 1, false, 10 ) );
static_assert( jkx::ReboundJK3MP( 2, 1, 1, 0, 0 ) == jkx::jumpMove_t::None );
static_assert( jkx::ReboundJK3MP( 3, 1, 1, 249, -1199 ) == jkx::jumpMove_t::ReboundRight );
static_assert( jkx::ReboundJK3MP( 3, 1, -1, 250, 0 ) == jkx::jumpMove_t::None );
static_assert( jkx::ReboundJK3MP( 3, -1, 0, 10, -1200 ) == jkx::jumpMove_t::None );
static_assert( jkx::ReboundJK3MP( 3, -1, 0, 10, 0 ) == jkx::jumpMove_t::ReboundBack );
static_assert( jkx::GrabWallJK3( -0.2f, 0.71f, false, 0 ) );
static_assert( !jkx::GrabWallJK3( 0.21f, 1, false, 0 ) );
static_assert( !jkx::GrabWallJK3( 0, 0.7f, false, 0 ) );
static_assert( !jkx::GrabWallJK3( 0, 1, false, 1 ) );
static_assert( jkx::HoldWallJK3( 101, 0.9f, 0.2f ) );
static_assert( !jkx::HoldWallJK3( 100, 0.9f, 0.2f ) );
static_assert( !jkx::HoldWallJK3( 101, 1, 0 ) );
static_assert( jkx::CrestJK3( 0.51f, 0.5f, 0.71f ) );
static_assert( !jkx::CrestJK3( 0.5f, 0.5f, 0.71f ) );
static_assert( !jkx::CrestJK3( 0.51f, 0.0f, 0.71f ) );
static_assert( !jkx::CrestJK3( 0.51f, 0.5f, 0.7f ) );
static_assert( jkx::SpecialJumpMP( jkx::jumpMove_t::WallRunUp, true ) );
static_assert( !jkx::SpecialJumpMP( jkx::jumpMove_t::WallRunUp, false ) );

static_assert( jkx::PostureCrouches( jkx::playerPosture_t::Rolling, false ) );
static_assert( !jkx::PostureLowersEyes( jkx::playerPosture_t::Rolling, true ) );
static_assert( jkx::RollForDirectionMP( -1, 1 ) == jkx::jumpMove_t::RollBack );
static_assert( jkx::RollForDirectionMP( 0, -1 ) == jkx::jumpMove_t::RollLeft );
static_assert( !jkx::RollAllowedMP( false, 0, true, false, false, true, 0 ) );
static_assert( jkx::RollAllowedMP( false, 1, true, false, false, true, 0 ) );
static_assert( !jkx::RollAllowedMP( true, 1, true, false, true, true, 250 ) );
static_assert( jkx::RollAllowedMP( true, 1, true, false, true, true, 251 ) );
static_assert( jkx::RollAllowedMP( true, 1, false, true, false, false, 0 ) );
static_assert( !jkx::RollAllowedMP( false, 1, false, true, false, false, 0 ) );
static_assert( jkx::RollImpactMP( 4, false, true ) == 2 );
static_assert( jkx::CmdForRollMP( false, jkx::jumpMove_t::RollLeft, 320, 250 ).speed == 213 );
static_assert( !jkx::CmdForRollMP( false, jkx::jumpMove_t::RollLeft, 320, 200 ).force );
static_assert( jkx::CmdForRollMP( true, jkx::jumpMove_t::RollRight, 800, 250 ).speed == 160 );
static_assert( jkx::CmdForRollMP( true, jkx::jumpMove_t::RollRight, 1000, 250 ).speed == 600 );
static_assert( jkx::CmdForRollMP( true, jkx::jumpMove_t::RollBack, 300, 250 ).speed == 50 );
static_assert( jkx::CmdForRollMP( true, jkx::jumpMove_t::RollBack, 300, 50 ).forward == -127 );
static_assert( !jkx::CmdForRollMP( true, jkx::jumpMove_t::RollBack, 0, 250 ).force );
#include "src/game/jkx/movement/Direction.h"
#include "src/game/jkx/movement/PushCommand.h"

static_assert( jkx::PushBlockerAllowed( jkx::gameVariant_t::JK2SP, true, false, 30 ) );
static_assert( !jkx::PushBlockerAllowed( jkx::gameVariant_t::JK2SP, true, false, 31 ) );
static_assert( !jkx::PushBlockerAllowed( jkx::gameVariant_t::JK2SP, false, false, 0 ) );
static_assert( !jkx::PushBlockerAllowed( jkx::gameVariant_t::JK2MP, true, false, 0 ) );
static_assert( !jkx::PushBlockerAllowed( jkx::gameVariant_t::JK3SP, true, false, 0 ) );
static_assert( !jkx::PushBlockerAllowed( jkx::gameVariant_t::JK3MP, false, false, 0 ) );
static_assert( !jkx::PushBlockerAllowed( jkx::gameVariant_t::JK3MP, true, true, 0 ) );
static_assert( jkx::PushBlockerAllowed( jkx::gameVariant_t::JK3MP, true, false, 0 ) );
static_assert( jkx::PushBlockerAllowed( jkx::gameVariant_t::JK3MP, true, false, 30 ) );
static_assert( !jkx::PushBlockerAllowed( jkx::gameVariant_t::JK3MP, true, false, 31 ) );
static_assert( jkx::PushDistance( 16, 16 ) == 38.4f );
static_assert( jkx::PushSide( 0, 0 ) == 0 && jkx::PushSide( 0.5f, 0.5f ) == -1 );
static_assert( jkx::PushSide( 0.5f, 1 ) == 1 && jkx::PushSide( 1, 0 ) == -1 );
static_assert( !jkx::DanceWithBlocker( false, 0 ) && jkx::DanceWithBlocker( true, 0 ) );
static_assert( !jkx::DanceWithBlocker( true, -50 ) && jkx::DanceWithBlocker( true, -49 ) );
static_assert( jkx::PushComponent( -127, 200 ) == -200 && jkx::PushComponent( 64, 127 ) == 64 );
static_assert( jkx::ProjectedPushSpeed( jkx::gameVariant_t::JK2SP, 38.4f, 0 ) == 38 );
static_assert( jkx::ProjectedPushSpeed( jkx::gameVariant_t::JK3MP, 38.4f, 0 ) == 0 );
static_assert( !jkx::PushExpired( 2100, 2100 ) && jkx::PushExpired( 2100, 2101 ) );


static_assert( jkx::SetMovementDir( 5, 1, 0 ) == 0 );
static_assert( jkx::SetMovementDir( 0, 1, -127 ) == 1 );
static_assert( jkx::SetMovementDir( 0, 0, -1 ) == 2 );
static_assert( jkx::SetMovementDir( 0, -1, -1 ) == 3 );
static_assert( jkx::SetMovementDir( 0, -127, 0 ) == 4 );
static_assert( jkx::SetMovementDir( 0, -1, 1 ) == 5 );
static_assert( jkx::SetMovementDir( 0, 0, 127 ) == 6 );
static_assert( jkx::SetMovementDir( 0, 127, 1 ) == 7 );
static_assert( jkx::SetMovementDir( 2, 0, 0 ) == 1 && jkx::SetMovementDir( 6, 0, 0 ) == 7 );
static_assert( jkx::SetMovementDir( 3, 0, 0 ) == 3 && jkx::SetMovementDir( 4, 0, 0 ) == 4 );
static_assert( !jkx::LegsForward( true, -1, 1 ) && !jkx::LegsForward( false, 0, 0 ) &&
			   jkx::LegsForward( false, 0, 1 ) );
static_assert( jkx::MovementYawMP( 135.0f, 3 ) == -45.0f && jkx::MovementYawMP( -135.0f, 5 ) == 45.0f );
static_assert( jkx::MovementYawMP( 135.0f, 4 ) == 45.0f && jkx::MovementYawMP( 90.0f, 2 ) == 60.0f );
static_assert( jkx::LegSwingStepMP( 0.0f, 10, true ) == 13.0f );
static_assert( jkx::LegSwingStepMP( 19.0f, 10, false ) == 1.5f );
static_assert( jkx::LegSwingStepMP( 20.0f, 10, false ) == 3.0f );
static_assert( jkx::LegSwingStepMP( 40.0f, 10, false ) == 6.0f );
static_assert( jkx::MovementTorsoYawJK2MP( 2 ) == 11.25f && jkx::MovementTorsoYawJK2MP( 3 ) == -5.5f );

constexpr bool TorsoSwingJK2MP( ) {
	jkx::torsoPitchJK2MP_t pitch;
	pitch.Update( 20.0f, true, 10 );
	if ( pitch.angle != 0.0f || pitch.swinging ) {
		return false;
	}
	pitch.Update( 20.0f, false, 10 );
	if ( pitch.angle != 2.0f || !pitch.swinging ) {
		return false;
	}
	pitch.Update( -80.0f, true, 10 );
	if ( pitch.angle != -31.0f ) {
		return false;
	}
	pitch.Update( -80.0f, true, 200 );
	return pitch.angle == -60.0f && !pitch.swinging;
}

static_assert( TorsoSwingJK2MP( ) );
static_assert( jkx::LegPitchJK2MP( -240 ) == -12 && jkx::LegPitchJK2MP( 0 ) == 0 );
static_assert( jkx::SpineYawJK2MP( 0, 100, false ) == 20 && jkx::SpineYawJK2MP( 0, -100, false ) == -25 );
static_assert( jkx::SpineYawJK2MP( 10, 50, true ) == 0 );
static_assert( jkx::LookYawJK3MP( 70, 0 ).chest == 5 && jkx::LookYawJK3MP( -70, 0 ).chest == -5.5f );
static_assert( jkx::LookYawJK3MP( 50, 0 ).head > 29.99f && jkx::LookYawJK3MP( -55, 0 ).head < -32.99f );
static_assert( jkx::LookYawJK3MP( 50, 15 ).chest == 10 );
static_assert( jkx::LookAngleJK3MP( 0, 120, 70, true ) == 10.5f );
static_assert( jkx::LookAngleJK3MP( 10, 0, 70, true ) == 8.5f && jkx::LookAngleJK3MP( 10, 0, 70, false ) == 0 );
static_assert( jkx::ChestAngleJK3MP( 0, 4 ) == 4 && jkx::ChestAngleJK3MP( 2, 4 ) == 3 );
constexpr jkx::lookTargetJK3MP_t gaze{ 2, 123, 5 };
static_assert( gaze.Matches( 2, 123, 5 ) && !gaze.Matches( 2, 123, 6 ) && !gaze.Matches( 2, 456, 5 ) &&
			   !gaze.Matches( 3, 123, 5 ) );

constexpr bool ReplayMovementDir( ) {
	jkx::movementDirHistory_t history;
	history.Record( 12, 6 );
	history.Record( 13, 3 );
	history.Record( 13, jkx::SetMovementDir( history.Restore( 12 ), 0, 0 ) );
	history.Record( 12 + jkx::movementDirHistory_t::capacity, 4 );
	return history.Restore( 13 ) == 7 && history.Restore( 12 ) == 0;
}

static_assert( ReplayMovementDir( ) );
static_assert( jkx::ForceHoldMP( false, false, true, 3 ) == jkx::forceHoldMP_t::Grip );
static_assert( jkx::ForceHoldMP( true, true, true, 3 ) == jkx::forceHoldMP_t::Grip );
static_assert( jkx::ForceHoldMP( true, false, false, 3 ) == jkx::forceHoldMP_t::Lightning );
static_assert( jkx::ForceHoldMP( true, false, true, 2 ) == jkx::forceHoldMP_t::Lightning );
static_assert( jkx::ForceHoldMP( true, false, true, 3 ) == jkx::forceHoldMP_t::TwoHandedLightning );
// FFA2: a cold model switch retained BOTH_RUN2, but the client advanced
// from sample 8 to 20 without simulating sample 9 (heavy right foot).
static_assert( jkx::CrossedStepMP( true, 7, 19, 8 ) );
static_assert( jkx::CrossedStepMP( true, 7, 19, 10 ) );
static_assert( !jkx::CrossedStepMP( true, 7, 19, 11 ) );
static_assert( jkx::CrossedStepMP( true, 7, 19, 16 ) );
static_assert( !jkx::CrossedStepMP( true, 7, 19, 19 ) );
static_assert( !jkx::CrossedStepMP( true, 7, 19, 20 ) );
static_assert( jkx::CrossedStepMP( true, 19, 1, 20 ) );
static_assert( jkx::CrossedStepMP( false, 7, 19, 11 ) );
static_assert( !jkx::CrossedStepMP( false, 19, 1, 20 ) );
static_assert( jkx::MissedLoopStepJK2MP( 19, 2 ) && !jkx::MissedLoopStepJK2MP( 19, 1 ) );

constexpr bool CheckLandingStepMP( ) {
	int cycle = 62;
	if ( jkx::LandingStepMP( cycle, 0.99f, false, false, false, false ) || cycle != 62 ||
		 jkx::LandingStepMP( cycle, 1.5f, false, true, false, false ) || cycle != 62 ||
		 !jkx::LandingStepMP( cycle, 2.0f, true, false, true, false ) || cycle != 0 ) {
		return false;
	}
	// At 62 a run tick would have splashed. Landing resets the cycle first.
	if ( jkx::SplashMP( cycle, 16, true, true, 200, false, true, true ) || cycle != 6 ||
		 !jkx::LandingStepMP( cycle, 7.0f, false, false, false, false ) || cycle != 0 ) {
		return false;
	}
	cycle = 91;
	if ( jkx::LandingStepMP( cycle, 3.51f, true, false, false, false ) || cycle != 0 ) {
		return false;
	}
	cycle = 19;
	return !jkx::LandingStepMP( cycle, 1.0f, false, false, false, true ) && cycle == 0;
}

static_assert( CheckLandingStepMP( ) );

constexpr bool CheckSplashCycleMP( ) {
	int cycle = 58;
	return !jkx::SplashMP( cycle, 16, false, true, 200, false, true, true ) && cycle == 58 &&
		   !jkx::SplashMP( cycle, 16, true, false, 5, false, true, true ) && cycle == 58 &&
		   jkx::SplashMP( cycle, 16, true, true, 200, false, true, true ) && cycle == 64 &&
		   !jkx::SplashMP( cycle, 16, true, false, 4, false, true, true ) && cycle == 0 &&
		   !jkx::SplashMP( cycle, 160, true, true, 0, false, true, false ) && cycle == 64 &&
		   !jkx::SplashMP( cycle, 250, true, true, 0, true, true, true ) && cycle == 189 &&
		   jkx::SplashMP( cycle, 16, true, true, 0, false, false, true ) && cycle == 192 &&
		   !jkx::SplashMP( cycle, 160, true, true, 0, false, true, true ) && cycle == 0;
}

static_assert( CheckSplashCycleMP( ) );

// Run across dry ground into shallow water. Preserve the dry phase
// and emit once per crossing, including after the byte wraps.
constexpr bool CheckSplashCrossingsMP( ) {
	int cycle = 0;
	for ( int tick = 1; tick <= 80; ++tick ) {
		const bool splash = jkx::SplashMP( cycle, 16, true, true, 200, false, true, tick > 11 );
		if ( splash != ( tick == 32 || tick == 54 || tick == 75 ) ) {
			return false;
		}
	}
	return cycle == 224;
}

static_assert( CheckSplashCrossingsMP( ) );
static_assert( !jkx::ChokeLegsMP( false, false ) );
static_assert( !jkx::ChokeLegsMP( false, true ) );
static_assert( !jkx::ChokeLegsMP( true, true ) );
static_assert( jkx::ChokeLegsMP( true, false ) );
static_assert( !jkx::SpecialJumpMP( jkx::jumpMove_t::FlipBack, true ) );
static_assert( jkx::SpecialJumpMP( jkx::jumpMove_t::Backflip, false ) );
static_assert( !jkx::SpecialJumpMP( jkx::jumpMove_t::StopLeft, false ) );
static_assert( jkx::SpecialJumpMP( jkx::jumpMove_t::StopLeft, true ) );
static_assert( !jkx::RestartJumpMP( 100, 100, 800, jkx::jumpMove_t::Backflip, false ) );
static_assert( !jkx::RestartJumpMP( 99, 100, 800, jkx::jumpMove_t::Backflip, false ) );
static_assert( jkx::RestartJumpMP( 799, 100, 800, jkx::jumpMove_t::Backflip, false ) );
static_assert( !jkx::RestartJumpMP( 799, 100, 800, jkx::jumpMove_t::Backflip, true ) );
static_assert( !jkx::RestartJumpMP( 799, 100, 800, jkx::jumpMove_t::FlipBack, false ) );
static_assert( jkx::RestartJumpMP( 800, 100, 800, jkx::jumpMove_t::FlipBack, true ) );
static_assert( !jkx::RestartJumpMP( 801, 100, -1, jkx::jumpMove_t::FlipBack, false ) );
constexpr jkx::speedJumpJK2MP_t acceleratedWall{ 4, 1016, jkx::jumpMove_t::WallRunLeft };
static_assert( acceleratedWall.Matches( 4, 1016, jkx::jumpMove_t::WallRunLeft ) );
static_assert( !acceleratedWall.Matches( 5, 1016, jkx::jumpMove_t::WallRunLeft ) );
static_assert( !acceleratedWall.Matches( 4, 1032, jkx::jumpMove_t::WallRunLeft ) );
static_assert( !acceleratedWall.Matches( 4, 1016, jkx::jumpMove_t::DismountLeft ) );
static_assert( jkx::JumpLegHoldMP( 1850, true ) == 1088 );
static_assert( jkx::JumpLegHoldMP( 1850, false ) == 1850 );
static_assert( !jkx::JumpLegsOnlyMP( jkx::jumpMove_t::StopLeft, true, false ) );
static_assert( !jkx::JumpLegsOnlyMP( jkx::jumpMove_t::StopRight, true, true ) );
static_assert( jkx::JumpLegsOnlyMP( jkx::jumpMove_t::DismountRight, true, false ) );
static_assert( jkx::JumpLegsOnlyMP( jkx::jumpMove_t::WallRunLeft, false, true ) );
static_assert( !jkx::JumpLegsOnlyMP( jkx::jumpMove_t::DismountLeft, false, false ) );
using jkx::gameVariant_t;
static_assert( jkx::GameVariant( jkx::GAME_JK2, false ) == gameVariant_t::JK2SP );
static_assert( jkx::GameVariant( jkx::GAME_JK2, true ) == gameVariant_t::JK2MP );
static_assert( jkx::GameVariant( jkx::GAME_JK3, false ) == gameVariant_t::JK3SP );
static_assert( jkx::GameVariant( jkx::GAME_JK3, true ) == gameVariant_t::JK3MP );
static_assert( jkx::GameVariant( jkx::TITLE_UNSET, true ) == gameVariant_t::NONE );
static_assert( jkx::GameVariant( jkx::TITLE_UNSET, false ) == gameVariant_t::NONE );
static_assert( jkx::CampaignTitle( jkx::GAME_JK3, true ) == jkx::TITLE_UNSET );
static_assert( jkx::CampaignTitle( jkx::GAME_JK2, true ) == jkx::TITLE_UNSET );
static_assert( jkx::EffectiveTitle( jkx::GAME_JK3, jkx::GAME_JK2 ) == jkx::GAME_JK2 );
static_assert( jkx::EffectiveTitle( jkx::GAME_JK2, jkx::TITLE_UNSET ) == jkx::GAME_JK2 );
static_assert( jkx::EffectiveTitle( jkx::TITLE_UNSET, jkx::GAME_JK3 ) == jkx::TITLE_UNSET );

#include "../../../src/game/jkx/entity/StationPolicy.h"
#include "StationTest.inl"
#include "CampaignInventoryTest.inl"
#include "CampaignPullDisarmTest.inl"
#include "DisarmTest.inl"
#include "PullDisarmMPTest.inl"
#include "NPCFireTest.inl"
#include "../../../src/game/jkx/sp/ai/GalakShield.h"
#include "../../../src/game/jkx/ai/ProbeFlight.h"
#include "../../../src/game/jkx/ai/JediTactics.h"
#include "../../../src/game/jkx/gamesys/Timer.h"
#include "../../../src/game/jkx/jk3mp/ai/Timers.h"
#include "../../../src/game/jkx/jk3sp/ai/JediTactics.h"
#include "../../../src/game/jkx/ai/AlertSenses.h"
#include "../../../src/game/jkx/ai/StormtrooperTactics.h"
#include "../../../src/game/jkx/ai/SquadTactics.h"
#include "src/idlib/math/RandomInteger.h"
#include "../../../src/game/jkx/weapon/JK2CombatPolicy.h"
#include "V8CampaignTest.inl"
#include "V8DamageTest.inl"
#include "../../../src/game/jkx/gamesys/PlayerAnimation.h"
#include "../../../src/game/jkx/jk3sp/WindPose.h"

static_assert( !jkx::WindWeaponReady( false, false, false, 2999 ) );
static_assert( jkx::WindWeaponReady( false, false, false, 3000 ) );
static_assert( jkx::WindWeaponReady( true, true, false, 0 ) );
static_assert( !jkx::WindWeaponReady( true, false, false, 3000 ) );
static_assert( !jkx::WindWeaponReady( true, true, true, 3000 ) );
static_assert( !jkx::FacingGust( 0.65f, false ) );
static_assert( jkx::FacingGust( 0.651f, false ) );
static_assert( !jkx::FacingGust( 1.0f, true ) );
#include "../../../src/game/jkx/gamesys/Idle.h"

static_assert( !jkx::IdleDue( 5300, 300 ) && jkx::IdleDue( 5301, 300 ) );

static bool CheckClientIdle( ) {
	if ( strcmp( jkx::TurnAnimForLegsAnim( "BOTH_STAND1IDLE1", true ), "BOTH_TURNSTAND1" ) ||
		 strcmp( jkx::TurnAnimForLegsAnim( "BOTH_SABERSLOW_STANCE", false ), "BOTH_TURNSTAND2" ) ||
		 strcmp( jkx::TurnAnimForLegsAnim( "BOTH_STAND3", true ), "BOTH_TURNSTAND3" ) ||
		 strcmp( jkx::TurnAnimForLegsAnim( "BOTH_STAND4IDLE1", false ), "BOTH_TURNSTAND4" ) ||
		 strcmp( jkx::TurnAnimForLegsAnim( "BOTH_STAND5", true ), "BOTH_TURNSTAND5" ) ||
		 strcmp( jkx::TurnAnimForLegsAnim( "BOTH_CROUCH1IDLE", false ), "BOTH_TURNCROUCH1" ) ||
		 jkx::TurnAnimForLegsAnim( "BOTH_STAND4IDLE1", true ) || jkx::TurnAnimForLegsAnim( "BOTH_RUN1", false ) ) {
		return false;
	}
	int idleTime = 9200;
	jkx::ResetIdleTime( 3000, idleTime );
	if ( idleTime != 9200 || jkx::IdleDue( 14200, idleTime ) ) {
		return false;
	}
	jkx::ResetIdleTime( 9500, idleTime );
	return idleTime == 9500 && jkx::IdleDue( 14501, idleTime ) &&
		   !strcmp( jkx::IdleClip( "BOTH_STAND1", false ), "BOTH_STAND1IDLE1" ) &&
		   !strcmp( jkx::IdleClip( "BOTH_STAND2", false ), "BOTH_STAND2IDLE1" ) &&
		   !strcmp( jkx::IdleClip( "BOTH_STAND2", true ), "BOTH_STAND2IDLE2" ) &&
		   !strcmp( jkx::IdleClip( "BOTH_STAND3", false ), "BOTH_STAND3IDLE1" ) &&
		   jkx::StandingAnim( "BOTH_STAND4", false ) && !jkx::StandingAnim( "BOTH_STAND5", true ) &&
		   jkx::StandingAnim( "BOTH_ATTACK3", true ) && !jkx::StandingAnim( "BOTH_ATTACK3", false ) &&
		   !jkx::IdleClip( "BOTH_ATTACK3", false ) && jkx::IdleVariation( "BOTH_STAND2IDLE2" ) &&
		   !jkx::IdleVariation( "BOTH_STAND2" );
}

static_assert( jkx::ResumeForceHold( 2, false, false ) );
static_assert( !jkx::ResumeForceHold( 3, true, false ) );
static_assert( !jkx::ResumeForceHold( 3, false, true ) );
static_assert( !jkx::ResumeForceHold( 1, false, false ) );
static_assert( !jkx::BodyShotStarted( 399, 400, 1, 1 ) );
static_assert( !jkx::BodyShotStarted( 400, -1, 1, 1 ) );
static_assert( !jkx::BodyShotStarted( 400, 400, 2, 1 ) );
static_assert( jkx::BodyShotStarted( 400, 400, 1, 1 ) );
static_assert( jkx::RestartBodyShot( true, true, 400, 200 ) );
static_assert( !jkx::RestartBodyShot( true, true, 400, 400 ) );
static_assert( !jkx::RestartBodyShot( true, false, 400, 200 ) );
static_assert( !jkx::RestartBodyShot( false, true, 400, 200 ) );
#include "../../../src/game/jkx/sp/WeaponSelection.h"
#include "LastChargeTest.inl"
#include "CampaignSelectionTest.inl"
#include "../../../src/game/jkx/jk3sp/weapon/Combat.h"
#include "src/game/jkx/jk3mp/Deployment.h"
#include "src/game/jkx/mp/Deployment.h"

static_assert( jkx::DeploymentContact( true, true, true, false, false, false ) ==
			   jkx::deploymentContact_t::SKIP_OWNER );
static_assert( jkx::DeploymentContact( false, true, false, false, true, false ) == jkx::deploymentContact_t::DELAY );
static_assert( jkx::DeploymentContact( true, true, false, true, false, false ) == jkx::deploymentContact_t::DELAY );
static_assert( jkx::DeploymentContact( true, false, false, true, false, false ) == jkx::deploymentContact_t::MOUNT );
static_assert( jkx::DeploymentContact( true, false, false, false, true, false ) == jkx::deploymentContact_t::MOUNT );
static_assert( jkx::DeploymentContact( false, false, false, true, true, false ) == jkx::deploymentContact_t::REBOUND );
static_assert( jkx::DeploymentContact( true, false, false, false, false, false ) == jkx::deploymentContact_t::REBOUND );
static_assert( jkx::DeploymentContact( true, false, false, false, false, true ) == jkx::deploymentContact_t::EXPLODE );
static_assert( jkx::DetPackExitMP( true, false, 1, true, true ) == jkx::packExit_t::REMOVE );
static_assert( jkx::DetPackExitMP( true, false, 1, false, true ) == jkx::packExit_t::PRIME );
static_assert( jkx::DetPackExitMP( true, false, 1, true, false ) == jkx::packExit_t::PRIME );
static_assert( jkx::DetPackExitMP( false, false, 1, false, true ) == jkx::packExit_t::KEEP );
static_assert( jkx::DetPackExitMP( true, true, 1, true, true ) == jkx::packExit_t::KEEP );
static_assert( jkx::DetPackExitMP( true, false, 0, true, true ) == jkx::packExit_t::KEEP );
static_assert( jkx::DetPackMountDelayMP( 120, 0 ) == 30000 );
static_assert( jkx::DetPackMountDelayMP( 120, 180 ) == 60 );
static_assert( jkx::DetPackMountDelayMP( 120, 120 ) == 0 );
static_assert( jkx::DetPackDamageDelayMP( 0 ) == 50 && jkx::DetPackDamageDelayMP( 50 ) == 100 );
static_assert( jkx::DetPackRemoteDelayMP( 0 ) == 100 && jkx::DetPackRemoteDelayMP( 0.5f ) == 200 );
static_assert( jkx::DetPackRemoteDelayMP( 0.999f ) == 299 );
static_assert( jkx::DetPackContactMP( 0 ) && jkx::DetPackContactMP( 0.5f ) && !jkx::DetPackContactMP( 1 ) );
static_assert( jkx::DetPackRebound( -20.0f, 1.0f, 5 ) == -10.0f );
static_assert( jkx::DetPackRebound( 10.0f, -1.0f, 10 ) == 0.0f );


static_assert( jkx::TimedTrapMP( false, true ) && !jkx::TimedTrapMP( true, true ) );
static_assert( !jkx::TimedTrapMP( false, false ) && !jkx::TimedTrapMP( true, false ) );
static_assert( jkx::TrapActivationMP( false ) == 1000 && jkx::TrapActivationMP( true ) == 2000 );
static_assert( jkx::TripwireTriggeredMP( false, true ) && jkx::TripwireTriggeredMP( true, false ) );
static_assert( !jkx::TripwireTriggeredMP( false, false ) );
static_assert( jkx::TrapActivationJK3( false ) == 1000 && jkx::TrapActivationJK3( true ) == 2000 );
static_assert( !jkx::ProximityExpiredJK3( 31000, 3000 ) && jkx::ProximityExpiredJK3( 31001, 3000 ) );
static_assert( !jkx::TriggersProximityJK3( 128 * 128, false, false ) );
static_assert( jkx::TriggersProximityJK3( 127 * 127, false, false ) );
static_assert( !jkx::TriggersProximityJK3( 100, true, false ) && jkx::TriggersProximityJK3( 100, true, true ) );
static_assert( jkx::LimitDeploymentsJK3( 1, true ) && !jkx::LimitDeploymentsJK3( 2, true ) );
static_assert( jkx::LimitDeploymentsJK3( 2, false ) );

#include "src/game/jkx/mp/RocketLock.h"
#include "src/game/jkx/mp/Charge.h"
#include "src/game/jkx/jk3mp/LegacyFixes.h"
#include "src/game/jkx/weapon/ArsenalPickupPolicy.h"
#include "src/game/jkx/sp/weapon/ArsenalPickup.h"
#include "src/game/jkx/sp/hud/AmmoWarning.h"

static bool CheckWeaponAttackClipsJK3MP( ) {
	return !strcmp( jkx::WeaponAttackClipJK3MP( 14, true, "" ), "BOTH_ATTACK3" ) &&
		   !strcmp( jkx::WeaponAttackClipJK3MP( 14, false, "" ), "BOTH_ATTACK2" ) &&
		   !strcmp( jkx::WeaponAttackClipJK3MP( 13, true, "" ), "BOTH_ATTACK2" ) &&
		   !strcmp( jkx::WeaponAttackClipJK3MP( 13, false, "" ), "BOTH_STAND1" ) &&
		   !strcmp( jkx::WeaponAttackClipJK3MP( 0, false, "BOTH_ATTACK2" ), "BOTH_ATTACK2" ) &&
		   !strcmp( jkx::WeaponAttackClipJK3MP( 3, true, "BOTH_ATTACK4" ), "BOTH_ATTACK4" );
}

static_assert( jkx::WeaponCheck( 0, 1, 0 ) );
static_assert( !jkx::WeaponCheck( 5, 8, 6 ) );
static_assert( jkx::WeaponCheck( 6, 8, 6 ) );
static_assert( jkx::WeaponCheck( -1, 40, 50 ) );
static_assert( jkx::AmmoLowCountSP( false, 120 ) == 0 );
static_assert( jkx::AmmoLowCountSP( true, 120 ) == 120 );
static_assert( jkx::CheckAmmoSP( 1, false, 0, 15 ) == 1 );
static_assert( jkx::CheckAmmoSP( 0, true, 15, 15 ) == 1 );
static_assert( jkx::CheckAmmoSP( 1, true, 0, 15 ) == 2 );
static_assert( jkx::CheckAmmoSP( 2, true, 16, 15 ) == 0 );
static_assert( jkx::CheckAmmoSP( 2, true, -1, 15 ) == 0 );
static_assert( jkx::AmmoWarningSoundSP( 2, 1 ) && jkx::AmmoWarningSoundSP( 1, 2 ) );
static_assert( !jkx::AmmoWarningSoundSP( 1, 1 ) && !jkx::AmmoWarningSoundSP( 1, 0 ) );
static_assert( jkx::DrawAmmoWarningSP( 2, true, true ) );
static_assert( !jkx::DrawAmmoWarningSP( 1, true, true ) && !jkx::DrawAmmoWarningSP( 2, false, true ) );
static_assert( !jkx::DrawAmmoWarningSP( 2, true, false ) );
#include "src/game/jkx/mp/MovementSpeed.h"

constexpr bool CheckClientSpeedMP( ) {
	jkx::speedMP_t serverJK2{ false, 317 };
	jkx::speedMP_t serverJK3{ true, 317 };
	serverJK2.Saber( 1, true, true, false, false );
	serverJK3.Saber( 1, true, true, false, false );
	if ( serverJK2.speed != 237 || serverJK3.speed != 237.75f || jkx::speedMP_t{ false, -1 }.speed != 0 ||
		 jkx::speedMP_t{ true, 32768 }.speed != 32767 ) {
		return false;
	}
	jkx::speedMP_t outcast{ false };
	outcast.Force( true, true, 1.25f, true, false );
	if ( outcast.speed != 312.0f ) {
		return false;
	}
	outcast.Saber( 3, true, true, true, false );
	if ( outcast.speed != 140.0f ) {
		return false;
	}
	jkx::speedMP_t academy{ true };
	academy.Force( true, true, 1.7f, false, false );
	if ( academy.speed != 127.5f ) {
		return false;
	}
	academy.Saber( 7, true, true, false, false );
	if ( academy.speed != 127.5f * 0.6f ) {
		return false;
	}
	jkx::speedMP_t strong{ true };
	strong.Saber( 3, false, false, false, true );
	jkx::speedMP_t spin{ true };
	spin.Saber( 3, true, false, true, true );
	jkx::speedMP_t gripped{ true };
	gripped.Force( false, false, 1.7f, true, true );
	return strong.speed == 150.0f && spin.speed == 75.0f && gripped.speed == 170.0f;
}

static_assert( CheckClientSpeedMP( ) );
static_assert( jkx::ResetSpeedSmashJK2MP( 0, 0 ) );
static_assert( jkx::ResetSpeedSmashJK2MP( -99, 100 ) );
static_assert( !jkx::ResetSpeedSmashJK2MP( -100, 100 ) );
static_assert( !jkx::ResetSpeedSmashJK2MP( -120, -120 ) );
static_assert( !jkx::ResetSpeedSmashJK2MP( 0, -200 ) );

constexpr bool CheckSaberSpeedReplayMP( ) {
	const jkx::saberSpeedMP_t cut{ 200, 400, true, false, false };
	const jkx::saberSpeedMP_t corrected{ 180, 300, false, true, true };
	const jkx::saberSpeedMP_t empty;
	return jkx::ReplaySaberSpeedMP( 240, 160, false, true, empty, cut ).attack &&
		   jkx::ReplaySaberSpeedMP( 240, 220, false, true, corrected, cut ).spinning &&
		   !jkx::ReplaySaberSpeedMP( 240, 220, false, true, corrected, cut ).attack &&
		   !jkx::ReplaySaberSpeedMP( 300, 220, false, true, corrected, cut ).Active( 300 ) &&
		   !jkx::ReplaySaberSpeedMP( 240, 160, true, true, empty, cut ).attack &&
		   !jkx::ReplaySaberSpeedMP( 240, 160, false, false, empty, cut ).attack &&
		   !jkx::ReplaySaberSpeedMP( 240, 200, false, true, empty, cut ).attack &&
		   !jkx::ReplaySaberSpeedMP( 190, 160, false, true, empty, cut ).attack &&
		   !jkx::ReplaySaberSpeedMP( 400, 160, false, true, empty, cut ).attack;
}

static_assert( CheckSaberSpeedReplayMP( ) );
#include "src/game/jkx/jk2mp/Scope.h"
#include "src/game/jkx/mp/SaberStyle.h"
#include "SaberLoadoutMPTest.inl"
#include "SaberLengthTest.inl"
#include "SaberActivationMPTest.inl"
#include "SaberStyleSPTest.inl"
#include "SaberChainTest.inl"
#include "HiltAttackTest.inl"
#include "SaberSpecialSPTest.inl"
#include "SaberInputMPTest.inl"
#include "SaberSpecialMPTest.inl"
#include "SaberSpecialContactTest.inl"
#include "SaberImpactTest.inl"
#include "SaberTraceMPTest.inl"
#include "SaberMissileTest.inl"
#include "SaberPressureMPTest.inl"
#include "SaberPressureSPTest.inl"
#include "SaberEntryS7Test.inl"
#include "S8SharedTest.inl"
#include "S8SPTest.inl"
#include "S8MPTest.inl"
#include "src/game/jkx/weapon/SaberMedia.h"
static_assert( jkx::SaberWallChannel( false, 9 ) == 0 && jkx::SaberWallChannel( true, 9 ) == 9 );
static_assert( !jkx::SaberWallDue( 199, 100 ) && jkx::SaberWallDue( 200, 100 ) );
#include "S9SharedTest.inl"
#include "S9SPTest.inl"
#include "S9MPTest.inl"
#include "src/game/jkx/ai/Flight.h"
static_assert( !jkx::FlyingCreature( false, false, false, -800, 800 ) );
static_assert( jkx::FlyingCreature( false, true, false, -800, 800 ) );
static_assert( jkx::FlyingCreature( false, false, true, -800, 800 ) );
static_assert( jkx::FlyingCreature( false, false, false, 0, 800 ) );
static_assert( !jkx::FlyingCreature( false, false, false, 0, 0 ) );
static_assert( jkx::FlyingCreature( true, false, false, 0, 0 ) );
static_assert( jkx::NavigationHeightJK3MP( true, 24 ) == 24 );
static_assert( jkx::NavigationHeightJK3MP( false, -24 ) == 0 );
static_assert( jkx::NavigationHeightJK3MP( false, 25 ) == 25 );
#include "N0SharedTest.inl"
#include "N0MPTest.inl"
#include "src/game/jkx/ai/EnemyContact.h"
static_assert( !jkx::AcceptEnemy( 100, 101, 0, false ) );
static_assert( !jkx::AcceptEnemy( 100, 100, 101, true ) );
static_assert( jkx::AcceptEnemy( 100, 100, 101, false ) );
static_assert( !jkx::AngerVoice( true, false, false, false, false ) );
static_assert( !jkx::AngerVoice( false, true, false, false, false ) );
static_assert( !jkx::AngerVoice( false, false, true, false, false ) );
static_assert( jkx::AngerVoice( false, false, true, true, false ) );
static_assert( !jkx::AngerVoice( false, false, false, false, true ) );
static_assert( jkx::AngerAlert( false, false, false, false ) );
static_assert( !jkx::AngerAlert( false, true, false, false ) );
static_assert( !jkx::AngerAlert( false, false, true, false ) );
static_assert( !jkx::RememberContact( true, true, false, false ) );
static_assert( jkx::RememberContact( true, true, true, false ) );
static_assert( !jkx::RememberContact( false, true, true, false ) );
static_assert( jkx::RememberContact( false, true, true, true ) );
static_assert( jkx::AllyJediDelay( 255 ) == 0 );
static_assert( jkx::AllyJediDelay( 256 ) == 1024 );
static_assert( jkx::AllyJediDelay( 2048 ) == 5000 );
static_assert( jkx::AllyJediDelay( 2049 ) == 2951 );
static_assert( jkx::AllyJediDelay( 4501 ) == 500 );
#include "N1SPTest.inl"
#include "N1SharedTest.inl"
#include "N1MPTest.inl"
#include "N2SharedTest.inl"
#include "N2SPTest.inl"
#include "N2MPTest.inl"
#include "N3SharedTest.inl"
#include "N3SPTest.inl"
#include "N3MPTest.inl"
#include "N4MPTest.inl"
#include "N4SPTest.inl"
#include "N4SharedTest.inl"
#include "N5SharedTest.inl"
#include "N5SPTest.inl"
#include "N5MPTest.inl"
#include "N6SharedTest.inl"
#include "N6SPTest.inl"
#include "N6ScoutTest.inl"
#include "N7RouteTest.inl"
#include "N7MPTest.inl"
#include "N7SharedTest.inl"
#include "N7SPTest.inl"
#include "N8SharedTest.inl"
#include "N8SPTest.inl"
#include "N8MPTest.inl"
#include "N9CorpseTest.inl"
#include "N9UseTest.inl"
#include "N9MPTest.inl"
#include "N10SquadTest.inl"
#include "N10SPTest.inl"
#include "N10MPTest.inl"
#include "N11TroopTest.inl"
#include "N11RocketTest.inl"
#include "N12GroundTest.inl"
#include "N12ProbeTest.inl"
#include "N12ArenaTest.inl"
#include "N12RemoteTest.inl"
#include "N12SeekerTest.inl"
#include "N13MarkTest.inl"
#include "N13MechanicalTest.inl"
#include "N14MineTest.inl"
#include "N14HowlerTest.inl"
#include "N14ArenaTest.inl"
#include "N15CaptureTest.inl"
#include "N15SandTest.inl"
#include "N15BeastTest.inl"
#include "N15ArenaTest.inl"
#include "N16BobaTest.inl"
#include "N16JetTest.inl"
#include "N16ArenaTest.inl"
#include "N17GalakTest.inl"
#include "N17SPTest.inl"
#include "N17WalkerTest.inl"
#include "J0JediTest.inl"
#include "J1EventsTest.inl"
#include "J2PredictionTest.inl"
#include "J2PursuitTest.inl"
#include "J2ArenaTest.inl"
#include "J3MotionTest.inl"
#include "J3JumpTest.inl"
#include "J3PursuitTest.inl"
#include "J3ArenaTest.inl"
#include "J4SightTest.inl"
#include "J4DefenseTest.inl"
#include "J4ArenaTest.inl"
#include "J5CampaignTest.inl"
#include "J5ArenaTest.inl"
#include "J5ContactTest.inl"
#include "J6RageTest.inl"
#include "J6PowerTest.inl"
#include "J6CampaignTest.inl"
#include "J6ArenaTest.inl"
#include "J7CampaignTest.inl"
#include "J7BladeTest.inl"
#include "J7ArenaTest.inl"
#include "J8AloraTest.inl"
#include "J8ArenaTest.inl"
#include "J8TavionTest.inl"
#include "J8TwinsTest.inl"
#include "J9RecoveryTest.inl"
#include "J9DrainTest.inl"
#include "S9ArenaThrowTest.inl"
#include "J9HiltTest.inl"
#include "J9LockTest.inl"
#include "J9FollowTest.inl"
#include "N18ReplicaTest.inl"
#include "N18InfantryTest.inl"
#include "src/game/jkx/jk3mp/ai/ActorState.h"
static_assert( jkx::ScriptSaberToggleJK3MP( true, true, false ) );
static_assert( jkx::ScriptSaberToggleJK3MP( false, false, false ) );
static_assert( !jkx::ScriptSaberToggleJK3MP( true, true, true ) && !jkx::ScriptSaberToggleJK3MP( false, true, true ) );

static constexpr bool CheckScriptScaleJK3MP( ) {
	int percent = 0;
	return jkx::ScriptScaleJK3MP( 1.259f, percent ) && percent == 125 && jkx::ScriptScaleJK3MP( -0.259f, percent ) &&
		   percent == -25 && jkx::ScriptScaleJK3MP( 10.25f, percent ) && percent == 1025 &&
		   !jkx::ScriptScaleJK3MP( 30000000.0f, percent );
}

static_assert( CheckScriptScaleJK3MP( ) );
#include "src/game/jkx/jk3/ai/BeastTiming.h"

static_assert( jkx::RequestSaberJK3MP( true, true, false, false, true, true ) );
static_assert( !jkx::RequestSaberJK3MP( true, true, false, true, false, false ) );
static_assert( !jkx::RequestSaberJK3MP( false, true, false, false, false, false ) );
static_assert( jkx::RequestSaberJK3MP( false, true, true, false, false, true ) );
static_assert( !jkx::RequestSaberJK3MP( false, false, false, false, false, true ) );
static_assert( !jkx::RequestSaberJK3MP( false, false, false, false, true, false ) );
static_assert( jkx::RequestSaberJK3MP( false, false, false, false, false, false ) );
static_assert( !jkx::BeastLostEnemyJK3( 17000, 2000, 15000 ) );
static_assert( jkx::BeastLostEnemyJK3( 17001, 2000, 15000 ) );
static_assert( jkx::ProbeCombatHeight( 0, 60, 24 ) == 12 );
static_assert( jkx::ProbeCombatHeight( 0, 4, 16, 2 ) == 2 );
static_assert( jkx::TuskenPatrolJK3( jkx::weapon_t::WP_TUSKEN_STAFF, true ) );
static_assert( jkx::TuskenPatrolJK3( jkx::weapon_t::WP_TUSKEN_RIFLE, false ) );
static_assert( !jkx::TuskenPatrolJK3( jkx::weapon_t::WP_TUSKEN_RIFLE, true ) );
static_assert( !jkx::TuskenPatrolJK3( jkx::weapon_t::WP_NOGHRI_STICK, false ) );
static_assert( jkx::TuskenTauntDueJK3( 2999, 97, 32, 500, 500 ) );
static_assert( !jkx::TuskenTauntDueJK3( 3000, 97, 32, 500, 500 ) );
static_assert( !jkx::TuskenTauntDueJK3( 0, 96, 32, 500, 500 ) );
static_assert( !jkx::TuskenTauntDueJK3( 0, 97, 32, 499, 500 ) );
#include "../../../src/game/jkx/jk3sp/ai/Spotlight.h"
static_assert( jkx::InSpotlight( 10256, 100, 25, 30, 25, 30 ) );
static_assert( !jkx::InSpotlight( 10257, 100, 25, 30, 25, 30 ) );
static_assert( !jkx::InSpotlight( 1, 100, 26, 30, 25, 30 ) );
static_assert( jkx::SpotlightSuspect( 90, 60, 20, 10, 11 ) );
static_assert( !jkx::SpotlightSuspect( 90, 61, 20, 10, 11 ) );
static_assert( !jkx::SpotlightSuspect( 90, 60, 20, 11, 11 ) );
#include "../../../src/game/jkx/sp/ai/Patrol.h"
#include "../../../src/game/jkx/entity/TriggerPolicy.h"
static_assert( jkx::GuardScan( 0.499f ) && !jkx::GuardScan( 0.5f ) );
static_assert( jkx::SearchFiresSP( false, false, false ) );
static_assert( !jkx::SearchFiresSP( false, true, false ) );
static_assert( !jkx::SearchFiresSP( true, false, true ) );
static_assert( jkx::SearchFiresSP( false, true, true ) );
static_assert( !jkx::PatrolDue( 1100, jkx::PatrolDeadline( 1000, 0.1f ) ) );
static_assert( jkx::PatrolDue( 1101, jkx::PatrolDeadline( 1000, 0.1f ) ) );
static_assert( jkx::SleepInterval( true, 2, true ) == 50 );
static_assert( jkx::SleepInterval( true, 2, false ) == 100 );
static_assert( jkx::SleepInterval( false, 2, true ) == 100 );
static_assert( jkx::SleepInterval( true, 1, true ) == 100 );
static_assert( jkx::ConcealedByTrigger( 64, true, false ) );
static_assert( !jkx::ConcealedByTrigger( 64, false, false ) );
static_assert( !jkx::ConcealedByTrigger( 64, true, true ) );
static_assert( !jkx::ConcealedByTrigger( 0, true, false ) );
#include "../../../src/game/jkx/ai/Ladder.h"
static_assert( jkx::LadderCommand( 1, true, false, false ) == 127 );
static_assert( jkx::LadderCommand( -1, true, false, false ) == 0 );
static_assert( jkx::LadderCommand( -1, false, false, false ) == -127 );
static_assert( jkx::LadderCommand( 0, false, false, false ) == 0 );
static_assert( jkx::LadderCommand( 1, false, true, false ) == 0 );
static_assert( jkx::LadderCommand( 1, false, true, true ) == 127 );
#include "SaberReleaseMPTest.inl"
#include "SaberMissileJK3MPTest.inl"
#include "SaberGuardMPTest.inl"
#include "SaberGuardSPTest.inl"
#include "SaberGuardJK3MPTest.inl"
#include "SaberTraceSPTest.inl"
#include "src/game/jkx/jk3mp/SaberClash.h"
static_assert( jkx::SaberAdvantageJK3MP( 4, 4 ) == jkx::saberClashJK3MP_t::BREAK_ATTACKER );
static_assert( jkx::SaberAdvantageJK3MP( 5, 4 ) == jkx::saberClashJK3MP_t::BOUNCE_DEFENDER );
static_assert( jkx::SaberAdvantageJK3MP( 6, 4 ) == jkx::saberClashJK3MP_t::BREAK_DEFENDER );
static_assert( jkx::SaberAttackPowerJK3MP( 1, true, 25, false ) == 5 );
static_assert( jkx::SaberAttackPowerJK3MP( 3, true, 25, false ) == 11 );
static_assert( jkx::SaberAttackPowerJK3MP( 7, true, 16, true ) == 1 );
static_assert( jkx::SaberDefensePowerJK3MP( jkx::LS_ROLL_STAB, 3 ) == 1 );
static_assert( jkx::WallBounceJK3( jkx::LS_A_JUMP_T__B_, true ) );
static_assert( !jkx::WallBounceJK3( jkx::LS_A_LUNGE, true ) );
static_assert( !jkx::WallBounceJK3( jkx::LS_A_T2B, false ) );
#include "SaberInputSPTest.inl"
#include "SaberPlaybackTest.inl"
#include "SaberStyleMPTest.inl"
#include "SaberPoseTest.inl"
static_assert( jkx::HiltAttackRestrictionJK3( jkx::LS_A_BACKSTAB, false ) != nullptr );
static_assert( jkx::HiltAttackRestrictionJK3( jkx::LS_A_BACKSTAB, true ) == nullptr );
static_assert( jkx::HiltAttackRestrictionJK3( jkx::LS_PULL_ATTACK_SWING, false ) != nullptr );
static_assert( jkx::HiltAttackRestrictionJK3( jkx::LS_PULL_ATTACK_SWING, true ) == nullptr );
static_assert( jkx::HiltAttackRestrictionJK3( jkx::LS_JUMPATTACK_ARIAL_RIGHT, true ) != nullptr );
static_assert( jkx::HiltAttackRestrictionJK3( jkx::LS_BUTTERFLY_RIGHT, true ) == nullptr );
static_assert( jkx::HiltAttackRestrictionJK3( jkx::LS_KICK_L_AIR, false ) != nullptr );
static_assert( jkx::HiltAttackRestrictionJK3( jkx::LS_DUAL_FB, true ) != nullptr );
static_assert( jkx::HiltAttackRestrictionJK3( jkx::LS_ROLL_STAB, true ) != nullptr );
static_assert( jkx::HiltAttackRestrictionJK3( jkx::LS_STABDOWN_DUAL, false ) != nullptr );
static_assert( jkx::HiltAttackRestrictionJK3( jkx::LS_A_T2B, true ) == nullptr );
static_assert( jkx::HiltTimedMoveJK3( jkx::LS_A_T2B ) );
static_assert( jkx::HiltTimedMoveJK3( jkx::LS_ROLL_STAB ) );
static_assert( !jkx::HiltTimedMoveJK3( jkx::LS_JUMPATTACK_CART_LEFT ) );
static_assert( !jkx::HiltTimedMoveJK3( jkx::LS_TAUNTAUN_ATTACK_LEFT ) );
static_assert( !jkx::HiltTimedMoveJK3( jkx::LS_DUAL_FB ) );
#include "src/game/jkx/jk3/weapon/SaberProfile.h"
static_assert( !jkx::ManualBladeOffJK3( 1, 0, true, false ) );
static_assert( jkx::ManualBladeOffJK3( 0, 1, false, true ) );
static_assert( !jkx::ManualBladeOffJK3( 1, 1, false, true ) );
static_assert( jkx::ManualBladeOffJK3( 7, 7, true, false ) );
#include "src/game/jkx/mp/SaberVisibility.h"
#include "src/game/jkx/mp/PrivateDuel.h"
#include "src/game/jkx/jk2mp/SaberContact.h"
#include "src/game/jkx/jk2mp/SaberAttack.h"
#include "src/game/jkx/force/Lightning.h"
#include "src/game/jkx/jk2mp/ForcePowers.h"
#include "src/game/jkx/mp/HeldForce.h"
#include "src/game/jkx/mp/Throw.h"
#include "src/game/jkx/sp/DeathDrops.h"
static_assert( jkx::MarkAmmoDropSP( false, 1 )[ 10 ] == 'b' );
static_assert( jkx::MarkAmmoDropSP( true, 1 )[ 10 ] == 'p' );
static_assert( jkx::MarkAmmoDropSP( false, 2 )[ 10 ] == 'm' );
static_assert( jkx::MarkAmmoDropSP( true, 2 )[ 10 ] == 'm' );
#include "SaberHiltSPTest.inl"
#include "SaberActivationSPTest.inl"
#include "ArenaDropTest.inl"

static_assert( jkx::DropOnSide( weapon_t::WP_BLASTER, false ) && jkx::DropOnSide( weapon_t::WP_BLASTER, true ) );
static_assert( !jkx::DropOnSide( weapon_t::WP_BOWCASTER, false ) && !jkx::DropOnSide( weapon_t::WP_BOWCASTER, true ) );
static_assert( !jkx::DropOnSide( weapon_t::WP_THERMAL, false ) && !jkx::DropOnSide( weapon_t::WP_THERMAL, true ) );
static_assert( jkx::DropOnSide( weapon_t::WP_TRIP_MINE, false ) && !jkx::DropOnSide( weapon_t::WP_TRIP_MINE, true ) );
static_assert( jkx::DropOnSide( weapon_t::WP_DET_PACK, false ) && !jkx::DropOnSide( weapon_t::WP_DET_PACK, true ) );
static_assert( !jkx::CanRecoverDrop( 2999, false ) && jkx::CanRecoverDrop( 3000, false ) );
static_assert( !jkx::CanRecoverDrop( 3000, true ) );

#include "src/game/jkx/mp/Taunt.h"

static_assert( jkx::AdmitTauntMP( false, jkx::TAUNT_TAUNT, false, true, false ) );
static_assert( !jkx::AdmitTauntMP( false, jkx::TAUNT_BOW, true, false, false ) );
static_assert( !jkx::AdmitTauntMP( false, jkx::TAUNT_TAUNT, true, false, true ) );
static_assert( jkx::AdmitTauntMP( true, jkx::TAUNT_TAUNT, false, false, false ) );
static_assert( !jkx::AdmitTauntMP( true, jkx::TAUNT_TAUNT, false, true, false ) );
static_assert( !jkx::AdmitTauntMP( true, jkx::TAUNT_BOW, false, false, false ) );
static_assert( jkx::AdmitTauntMP( true, jkx::TAUNT_MEDITATE, true, false, false ) );
static_assert( !jkx::AdmitTauntMP( true, jkx::TAUNT_GLOAT, true, false, true ) );
static_assert( jkx::AdmitTauntMP( true, jkx::TAUNT_FLOURISH, true, false, false ) );

static_assert( jkx::HeldGestureJK2MP( true, true, 1000, 1000, 500 ) );
static_assert( !jkx::HeldGestureJK2MP( true, true, 999, 1000, 500 ) );
static_assert( !jkx::HeldGestureJK2MP( true, true, 999, 500, 1000 ) );
static_assert( !jkx::HeldGestureJK2MP( false, true, 1000, 1000, 500 ) );
static_assert( !jkx::HeldGestureJK2MP( true, false, 1000, 1000, 500 ) );

constexpr bool TauntSnapshotMP( ) {
	for ( int i = jkx::TAUNT_TAUNT; i <= jkx::TAUNT_GLOAT; ++i ) {
		const int				hand	 = int( jkx::TauntHandMP( static_cast<jkx::taunt_t>( i ) ) );
		const int				low		 = hand & 7;
		const int				high	 = ( hand >> 3 ) & 1;
		const jkx::handExtend_t restored = static_cast<jkx::handExtend_t>( low | ( high << 3 ) );
		if ( jkx::TauntNumberMP( restored ) != i || jkx::KnockedDown( restored ) ) {
			return false;
		}
	}
	return true;
}

constexpr bool MeditationExitFixtureMP( ) {
	jkx::handExtend_t hand	= jkx::handExtend_t::Meditate;
	int				  until = 1100;
	// Eleven frames at 20 Hz. Both channels remain held until the final interval ends.
	jkx::InterruptTauntMP( hand, until, 1000, 550 );
	if ( hand != jkx::handExtend_t::None || until != 1550 || !jkx::MeditationExitMP( true, hand, until, 1549 ) ||
		 jkx::MeditationExitMP( true, hand, until, 1550 ) || jkx::MeditationExitMP( false, hand, until, 1000 ) ||
		 jkx::MeditationExitMP( true, jkx::handExtend_t::Knockdown, until, 1000 ) ) {
		return false;
	}
	hand = jkx::handExtend_t::Bow;
	jkx::InterruptTauntMP( hand, until, 1000, 550 );
	if ( until || hand != jkx::handExtend_t::None ) {
		return false;
	}
	hand = jkx::handExtend_t::Meditate;
	jkx::InterruptTauntMP( hand, until, 1000, 0 );
	return !jkx::MeditationExitMP( true, hand, until, 1000 ) && until == 0;
}

static_assert( MeditationExitFixtureMP( ) );
static_assert( TauntSnapshotMP( ) );
static_assert( jkx::TauntNumberMP( jkx::handExtend_t::ForceGetup ) == -1 );
static_assert( jkx::TauntNumberMP( jkx::handExtend_t::CounterPush ) == -1 );
#include "src/game/jkx/jk3mp/Telepathy.h"
#include "src/game/jkx/mp/Seeing.h"
#include "src/game/jkx/mp/Spectator.h"
#include "src/game/jkx/mp/DeathPose.h"
#include "src/game/jkx/jk3mp/Arm.h"

static constexpr bool ArmDamageJK3MP( ) {
	jkx::armDamageJK3MP_t damage;
	if ( damage.Record( jkx::HL_HAND_LT, 79, true, false ) || damage.Record( jkx::HL_ARM_LT, 1, true, true ) ||
		 damage.Record( jkx::HL_HAND_RT, 15, false, false ) || damage.Record( jkx::HL_ARM_RT, 65, false, false ) ||
		 damage.Record( jkx::HL_NONE, 20, true, false ) ||
		 damage.Record( jkx::HL_CHEST, 1, true, false ) != jkx::ARM_RIGHT ) {
		return false;
	}
	damage = { };
	if ( damage.Record( jkx::HL_ARM_LT, 52, true, false ) ||
		 damage.Record( jkx::HL_HAND_LT, 28, true, false ) != jkx::ARM_LEFT ) {
		return false;
	}
	jkx::armInjuryJK3MP_t injury;
	return !injury.Receive( 2, 1, jkx::ARM_LEFT, 200, 200 ) &&
		   !injury.Receive( 2, 2, jkx::ARM_LEFT | jkx::ARM_RIGHT, 200, 200 ) &&
		   !injury.Receive( 2, 2, jkx::ARM_RIGHT, 201, 200 ) && injury.Receive( 2, 3, jkx::ARM_LEFT, 100, 200 ) &&
		   !injury.Active( 2, true ) && !injury.Receive( 3, 3, jkx::ARM_RIGHT, 220, 220 ) &&
		   injury.Active( 3, true ) == jkx::ARM_LEFT && !injury.Active( 3, false ) && !injury.Active( 4, true ) &&
		   injury.Receive( 4, 4, jkx::ARM_RIGHT, 300, 300 ) && injury.Active( 4, true ) == jkx::ARM_RIGHT;
}

static_assert( ArmDamageJK3MP( ) );

static constexpr bool PainFeedbackMP( ) {
	jkx::painEventMP_t client;
	if ( client.Accept( 499 ) || !client.Accept( 500 ) || !client.direction || client.Accept( 999 ) ||
		 !client.Accept( 1000 ) || client.direction ) {
		return false;
	}
	jkx::damageFeedbackMP_t server;
	server.Add( 0, 9, 600, false );
	if ( server.Feedback( 600, true, false ) || server.count != 9 ) {
		return false;
	}
	server.Add( 1, 0, 616, false );
	if ( !server.Feedback( 616, true, false ) || server.count || server.debounce != 1316 ) {
		return false;
	}
	server.Add( 20, 0, 1316, false );
	if ( server.Feedback( 1316, true, false ) || server.count ) {
		return false;
	}
	server.Add( 1, 0, 1317, false );
	if ( !server.Feedback( 1317, false, false ) || server.twitch.direction ) {
		return false;
	}
	server.Add( 10, 0, 2200, true );
	return !server.Feedback( 2200, true, false ) && !server.count && server.debounce == 2400;
}

static_assert( PainFeedbackMP( ) );
static_assert( jkx::PainBandMP( 24 ) == 25 && jkx::PainBandMP( 25 ) == 50 && jkx::PainBandMP( 49 ) == 50 );
static_assert( jkx::PainBandMP( 50 ) == 75 && jkx::PainBandMP( 74 ) == 75 && jkx::PainBandMP( 75 ) == 100 );
static_assert( !jkx::LocalPainMP( true, false, true ) && jkx::LocalPainMP( true, true, true ) );
static_assert( jkx::LocalPainMP( false, false, true ) && !jkx::LocalPainMP( false, true, false ) );
static_assert( jkx::DamageImpulseMP( false, 245, false, true, 0.0f ).amount == 200 );
static_assert( jkx::DamageImpulseMP( false, 35, false, true, 0.0f ).scale == 1.0f );
static_assert( jkx::DamageImpulseMP( true, 80, false, false, 0.0f ).lock );
static_assert( jkx::DamageImpulseMP( true, 80, true, false, 1.0f ).amount == 0 );
static_assert( !jkx::DamageImpulseMP( true, 80, false, true, 0.0f ).lock );
static_assert( !jkx::DamageImpulseMP( true, 80, false, true, 0.5f ).lock );
static_assert( jkx::DamageImpulseMP( true, 80, false, true, 0.5f ).scale == 0.5f );
static_assert( jkx::DamageImpulseMP( true, 80, false, true, 1.0f ).lock );
static_assert( jkx::InjuredSaberRateJK3MP( jkx::LS_A_TL2BR, 6, jkx::ARM_LEFT ) == 0.65f );
static_assert( jkx::InjuredSaberRateJK3MP( jkx::LS_PARRY_UP, 1, jkx::ARM_RIGHT ) == 0.5f );
static_assert( jkx::InjuredSaberRateJK3MP( jkx::LS_PARRY_UP, 6, jkx::ARM_RIGHT ) == 1.0f );
static_assert( jkx::InjuredSaberRateJK3MP( jkx::LS_A_LUNGE, 1, jkx::ARM_LEFT ) == 1.0f );
static_assert( jkx::InjuredSaberDamageJK3MP( 35, jkx::ARM_LEFT ) == 10 );
static_assert( jkx::InjuredSaberDamageJK3MP( 2, jkx::ARM_RIGHT ) == 2 );
static_assert( jkx::InjuredSaberDamageJK3MP( 1, jkx::ARM_LEFT ) == 1 );
static_assert( jkx::InjuredSaberDamageJK3MP( 60, jkx::ARM_INTACT ) == 60 );
#include "src/game/jkx/jk3mp/Idle.h"

static_assert( !jkx::IdleResetJK3MP( false, true, false, 10.0f ) );
static_assert( jkx::IdleResetJK3MP( false, true, false, 10.1f ) );
static_assert( jkx::IdleResetJK3MP( true, true, false, 0.0f ) );
static_assert( jkx::IdleResetJK3MP( false, false, false, 0.0f ) );
static_assert( jkx::IdleResetJK3MP( false, true, true, 0.0f ) );

constexpr bool TestIdlePoseJK3MP( ) {
	jkx::idlePoseJK3MP_t idle;
	idle.Queue( 1, 2, 3, 5001 );
	if ( idle.Active( 1, 5001, 3750 ) || idle.Active( 2, 5000, 3750 ) || !idle.Active( 2, 8750, 3750 ) ||
		 idle.Active( 2, 8751, 3750 ) ) {
		return false;
	}
	idle.Queue( 2, 2, 0, 5100 );
	idle.Queue( 2, 2, 2, 5099 );
	idle.Queue( 2, 1, 2, 5101 );
	idle.Queue( 2, 2, 5, 5102 );
	return !idle.Active( 2, 5103, 3750 ) && idle.start == 5100;
}

static_assert( TestIdlePoseJK3MP( ) );

constexpr bool TestInitialIdlePoseJK3MP( ) {
	jkx::idlePoseJK3MP_t idle;
	idle.Initial( 0, 3, 1, 9600, 5100 );
	// The spawn arrives before the first life snapshot. Joining mid-clip
	// must leave only its original three seconds, not a new 7500 ms.
	if ( idle.Active( 0, 9600, 7500 ) || !idle.Active( 3, 12599, 7500 ) || idle.Active( 3, 12600, 7500 ) ) {
		return false;
	}
	idle.Queue( 3, 3, 0, 10000 );
	idle.Initial( 3, 3, 1, 10100, 5100 );
	idle.Initial( 3, 3, 1, 10300, 10400 );
	idle.Initial( 3, 2, 1, 10500, 10100 );
	return !idle.Active( 3, 10600, 7500 ) && idle.start == 10000;
}

static_assert( TestInitialIdlePoseJK3MP( ) );

constexpr bool InitialDeathPoseMP( ) {
	jkx::deathPose_t pending;
	pending.Initial( 0, 3, jkx::lastDeathPose + 1, 550, 520 );
	pending.Initial( 0, 3, 9, 550, 551 );
	pending.Initial( 0, 3, jkx::DEATH_CROUCHED, 550, 415 );
	if ( pending.Consume( 2, true ) || pending.Consume( 3, false ) ||
		 pending.Consume( 3, true ) != jkx::DEATH_CROUCHED || pending.time != 415 || pending.Consume( 3, true ) ) {
		return false;
	}
	pending.Initial( 6, 5, 1, 1500, 1100 );
	pending.Initial( 6, 6, jkx::lastDeathPose, 1600, 1400 );
	pending.Queue( 6, 6, 1, 1610 );
	return pending.time == 1400 && pending.Consume( 6, true ) == jkx::lastDeathPose;
}

static_assert( InitialDeathPoseMP( ) );

constexpr bool TestLimbEventsMP( ) {
	jkx::limbEventMP_t limb;
	if ( limb.Queue( 2, 1, jkx::HL_HEAD ) || limb.Queue( 2, 2, jkx::HL_NONE ) || limb.Queue( 2, 2, 255 ) ||
		 !limb.Queue( 2, 3, jkx::HL_ARM_LT ) || limb.Consume( 2, true ) || limb.Consume( 3, false ) ||
		 !limb.Consume( 3, true ) || limb.Consume( 3, true ) || limb.Queue( 3, 3, jkx::HL_HEAD ) ) {
		return false;
	}
	return limb.Queue( 4, 4, jkx::HL_HEAD ) && limb.Consume( 4, true ) && limb.region == jkx::HL_HEAD;
}

static_assert( TestLimbEventsMP( ) );

constexpr bool TestDeathPoses( ) {
	jkx::deathPose_t pending;
	pending.Queue( 2, 2, jkx::lastDeathPose + 1, 10 );
	pending.Queue( 2, 2, 0, 10 );
	if ( pending.Consume( 2, true ) ) {
		return false;
	}
	pending.Queue( 2, 2, 25, 30 );
	if ( pending.Consume( 2, false ) || pending.Consume( 2, true ) != 25 || pending.time != 30 ) {
		return false;
	}
	pending.Queue( 2, 2, 7, 40 );
	if ( pending.Consume( 2, true ) || pending.Consume( 3, true ) ) {
		return false;
	}
	pending.Queue( 3, 2, 8, 50 );
	pending.Queue( 3, 4, 1, 60 );
	if ( pending.Consume( 3, true ) || pending.Consume( 4, true ) != 1 ) {
		return false;
	}
	return true;
}

static_assert( TestDeathPoses( ) );

constexpr bool TestAcademySeeing( ) {
	int energy = 20;
	int until  = 0;
	return !jkx::ForceSeeingMP( 0, 100, energy, until ) && jkx::ForceSeeingMP( 2, 100, energy, until ) && energy == 0 &&
		   until == 20100 && !jkx::ForceSeeingMP( 2, 1600, energy, until ) && until == 20100 &&
		   jkx::ForceSeeingMP( 2, 1601, energy, until ) && until == 0 && !jkx::ForceSeeingMP( 2, 1602, energy, until );
}

static_assert( TestAcademySeeing( ) );
static_assert( jkx::MindTrickRadiusJK3MP( 2 ) == 512 && jkx::MindTrickRadiusJK3MP( 3 ) == 1024 );
static_assert( jkx::MindTrickTargetJK3MP( 1, true, false, 0, 0 ) );
static_assert( jkx::MindTrickTargetJK3MP( 2, false, true, -90, 90 ) );
static_assert( !jkx::MindTrickTargetJK3MP( 2, false, true, 0, -91 ) );
static_assert( !jkx::MindTrickTargetJK3MP( 2, false, true, 91, 0 ) );
static_assert( !jkx::MindTrickTargetJK3MP( 3, false, false, 0, 0 ) );
static_assert( jkx::MindTrickTargetJK3MP( 3, false, true, 0, 180 ) );
#include "src/game/jkx/mp/Holdable.h"

#include "src/game/jkx/mp/ObjectTrajectory.h"

static_assert( !jkx::MineThinkDueMP( 30119, 120 + jkx::DetPackMountDelayMP( 120, 0 ) ) );
static_assert( jkx::MineThinkDueMP( 30120, 120 + jkx::DetPackMountDelayMP( 120, 0 ) ) );

static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK2MP, 512, 1, false, 1, 0 ) == 0 );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK2MP, 500, 1, false, 1, 1 ) == 2 );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK3MP, 500, 1, false, 1, 0 ) == 2 );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK3MP, 500, 1, false, 0, 0 ) == 0 );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK3MP, 2500, 1, false, 0, 0 ) == 10 );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK3MP, 500, 1, true, 1, 0 ) == 0 );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK3MP, 500, 0.19f, false, 1, 0 ) == 0 );
static_assert( !jkx::MineThinkDueMP( 49, jkx::MineThinkDelayMP( true ) ) );
static_assert( jkx::MineThinkDueMP( 50, jkx::MineThinkDelayMP( true ) ) );
static_assert( !jkx::MineThinkDueMP( 149, 50 + jkx::MineThinkDelayMP( false ) ) );
static_assert( jkx::MineThinkDueMP( 150, 50 + jkx::MineThinkDelayMP( false ) ) );
static_assert( !jkx::MineThinkDueMP( 150, 64 + jkx::MineThinkDelayMP( false ) ) );
static_assert( !jkx::MineThinkDueMP( 150, 0 ) );
static_assert( jkx::ThermalSupportMP( jkx::gameVariant_t::JK2MP, false, true, 16 ) );
static_assert( jkx::ThermalSupportMP( jkx::gameVariant_t::JK3MP, false, true, 16 ) );
static_assert( !jkx::ThermalSupportMP( jkx::gameVariant_t::JK2SP, false, true, 16 ) );
static_assert( !jkx::ThermalSupportMP( jkx::gameVariant_t::JK3SP, false, true, 16 ) );
static_assert( !jkx::ThermalSupportMP( jkx::gameVariant_t::JK3MP, true, true, 16 ) );
static_assert( !jkx::ThermalSupportMP( jkx::gameVariant_t::JK2MP, false, false, 16 ) );
static_assert( !jkx::ThermalSupportMP( jkx::gameVariant_t::JK2MP, false, true, 0 ) );
static_assert( jkx::ObjectTravelMP( 0, 0.125f ) == -6.25f );
static_assert( jkx::ObjectTravelMP( 100, 0.125f ) == 6.25f );
static_assert( jkx::ObjectTravelMP( 100, 0 ) == 0 );
static_assert( jkx::GravityDelta( 100.0f, -jkx::objectGravityMP, 0.125f ) == 0.0f );
static_assert( jkx::GravityDelta( 100.0f, -400.0f, -0.125f ) == 150.0f );
static_assert( jkx::GravityDelta( 100.0f, -400.0f, 0.0f ) == 100.0f );
static_assert( jkx::ObjectStopsMP( 800, 0, 0.7f ) );
static_assert( !jkx::ObjectStopsMP( 800, 0.5f, 0.699f ) );
static_assert( !jkx::ObjectStopsMP( 800, 1, 1 ) );
static_assert( !jkx::ObjectStopsMP( 0, 0.5f, 1 ) );
static_assert( !jkx::ObjectStopsMP( -800, 0.5f, 1 ) );
static_assert( jkx::CanUseSentry( true, false, true, false ) );
static_assert( !jkx::CanUseSentry( true, true, true, false ) );
static_assert( !jkx::CanUseSentry( false, false, true, false ) );
static_assert( !jkx::CanUseSentry( true, false, false, false ) );
static_assert( !jkx::CanUseSentry( true, false, true, true ) );

static_assert( jkx::CanUseBinoculars( true, true, false, false, false ) );
static_assert( !jkx::CanUseBinoculars( false, true, false, false, false ) );
static_assert( !jkx::CanUseBinoculars( true, false, false, false, false ) );
static_assert( !jkx::CanUseBinoculars( true, true, true, false, false ) );
static_assert( !jkx::CanUseBinoculars( true, true, false, true, false ) );
static_assert( jkx::CanUseBinoculars( true, true, false, false, true ) );
static_assert( !jkx::CanUseBinoculars( false, true, false, false, true ) );
static_assert( !jkx::CanUseBinoculars( true, false, false, false, true ) );
static_assert( jkx::CanUseBinoculars( true, true, true, false, true ) );
static_assert( !jkx::CanUseBinoculars( true, true, false, true, true ) );

static_assert( jkx::MedPackHeal( false, 50, 100, false ) == 0 );
static_assert( jkx::MedPackHeal( true, 0, 100, false ) == 0 );
static_assert( jkx::MedPackHeal( true, 100, 100, false ) == 0 );
static_assert( jkx::MedPackHeal( true, 80, 100, false ) == 20 );
static_assert( jkx::MedPackHeal( true, 1, 200, false ) == 100 );
static_assert( jkx::MedPackHeal( false, 50, 100, true ) == 0 );
static_assert( jkx::MedPackHeal( true, 0, 100, true ) == 0 );
static_assert( jkx::MedPackHeal( true, 100, 100, true ) == 0 );
static_assert( jkx::MedPackHeal( true, 80, 100, true ) == 20 );
static_assert( jkx::MedPackHeal( true, 1, 200, true ) == 25 );

static_assert( jkx::ShotCost( jkx::weapon_t::WP_REPEATER, true, true ) == 15 );
static_assert( jkx::ShotCost( jkx::weapon_t::WP_REPEATER, true ) == 8 );
static_assert( jkx::WeaponSelectable( jkx::weapon_t::WP_BLASTER_PISTOL, 0, false, true ) );
static_assert( !jkx::WeaponSelectable( jkx::weapon_t::WP_BRYAR_PISTOL, 0, false ) );
static_assert( !jkx::WeaponSelectable( jkx::weapon_t::WP_DET_PACK, 0, false, true ) );
static_assert( jkx::WeaponSelectable( jkx::weapon_t::WP_DET_PACK, 0, true, true ) );
static_assert( jkx::ShotCost( jkx::weapon_t::WP_ROCKET_LAUNCHER, true ) == 2 );
static_assert( jkx::WeaponSelectable( jkx::weapon_t::WP_ROCKET_LAUNCHER, 1, false ) );
static_assert( jkx::ArenaCycleStep( 2, true ) == 0 && jkx::ArenaCycleStep( 0, false ) == 2 );
static_assert( jkx::ArenaCycleStep( 11, true ) == 12 && jkx::ArenaCycleStep( 12, true ) == 2 );
static_assert( jkx::ArenaSelection( false, false, 1, false ) == 12 );
static_assert( jkx::ArenaSelection( true, true, 1, true ) == 2 );
static_assert( jkx::ArenaSelection( true, true, 2, true ) == 12 );
static_assert( jkx::ArenaSelection( true, true, 3, false ) == 2 );
static_assert( jkx::ArenaSelection( true, true, 4, true ) == 0 );
static_assert( jkx::ArenaSelection( false, true, 4, true ) == -1 );
static_assert( jkx::ArenaSelection( true, true, 15, true ) == 14 );
static_assert( jkx::ArenaExplosiveCandidate( false, 0, 11, 0 ) == 11 );
static_assert( jkx::ArenaExplosiveCandidate( false, 0, 11, 1 ) == -1 );
static_assert( jkx::ArenaExplosiveCandidate( false, 0, 9, 1, true ) == 10 );
static_assert( jkx::ArenaExplosiveCandidate( true, 0, 11, 0 ) == 9 );
static_assert( jkx::ArenaExplosiveCandidate( true, 10, 9, 0 ) == 11 );
static_assert( jkx::ArenaWeapon( 0, true ) == jkx::weapon_t::WP_BLASTER_PISTOL );
static_assert( jkx::ArenaWeapon( 12, false ) == jkx::weapon_t::WP_STUN_BATON );
static_assert( jkx::ArenaWeapon( 12, true ) == jkx::weapon_t::WP_MELEE );
static_assert( !jkx::WeaponSelectable( jkx::ArenaWeapon( -1, false ), -1, false ) );
#include "src/game/jkx/mp/SlotImpulse.h"
static_assert( jkx::ArenaSelection( true, true, 16, true ) == 13 );
static_assert( jkx::ArenaSelection( true, false, 13, true ) == 14 );
static_assert( jkx::ArenaSelection( true, false, 14, true ) == 13 );
static_assert( jkx::ArenaSelection( true, true, 17, true ) == -1 );
static_assert( jkx::ArenaWeapon( 13, true ) == jkx::weapon_t::WP_BRYAR_PISTOL );
static_assert( jkx::ArenaWeapon( 14, true ) == jkx::weapon_t::WP_CONCUSSION );
static_assert( jkx::ArenaWeapon( 15, true ) == jkx::weapon_t::WP_STUN_BATON );
static_assert( !jkx::WeaponSelectable( jkx::ArenaWeapon( 13, true ), 1, false, true ) );
static_assert( jkx::WeaponSelectable( jkx::ArenaWeapon( 13, true ), 2, false, true ) );
static_assert( !jkx::WeaponSelectable( jkx::ArenaWeapon( 14, true ), 39, false, true ) );
static_assert( jkx::WeaponSelectable( jkx::ArenaWeapon( 14, true ), 40, false, true ) );
static_assert( jkx::ShotCost( jkx::ArenaWeapon( 14, true ), true, true ) == 50 );
static_assert( jkx::FireRule( jkx::ArenaWeapon( 14, true ), true, true ).fireTime == 1200 );
static_assert( jkx::FireRule( jkx::ArenaWeapon( 15, true ), false, true ).fireTime == 400 );

constexpr bool ArenaSlotRoundTrip( ) {
	int slot = 15;
	int mask = 0;
	for ( int i = 0; i < 16; ++i ) {
		mask |= 1 << slot;
		const int next = jkx::ArenaCycleStep( slot, true, true );
		if ( next < 0 || next > 15 || jkx::ArenaCycleStep( next, false, true ) != slot ) {
			return false;
		}
		const int event = jkx::ArenaWeaponImpulse( slot );
		if ( slot >= 13 &&
			 ( jkx::ExtendedArenaSlot( event, true ) != slot || jkx::ExtendedArenaSlot( event, false ) != -1 ||
			   jkx::ArenaWeapon( slot, false ) != jkx::weapon_t::WP_NONE ) ) {
			return false;
		}
		if ( jkx::ExtendedArenaSlot( slot, true ) != -1 || ( slot < 13 && event != slot ) ) {
			return false;
		}
		slot = next;
	}
	return slot == 15 && mask == 65535;
}

static_assert( ArenaSlotRoundTrip( ) );

// An inverse pair can still cycle in the wrong order. Check the actual
// neighbours from CG_NextWeapon_f/CG_PrevWeapon_f, including both wraps.
constexpr bool ArenaCycleOrder( bool academy ) {
	constexpr int outcast[]		= { 12, 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
	constexpr int jediAcademy[] = { 15, 12, 2, 0, 1, 3, 4, 5, 6, 7, 14, 8, 9, 10, 11, 13 };
	const int	 *order			= academy ? jediAcademy : outcast;
	const int	  count			= academy ? 16 : 13;
	for ( int i = 0; i < count; ++i ) {
		const int before = order[ i ];
		const int after	 = order[ ( i + 1 ) % count ];
		if ( jkx::ArenaCycleStep( before, true, academy ) != after ||
			 jkx::ArenaCycleStep( after, false, academy ) != before ) {
			return false;
		}
	}
	return jkx::ArenaCycleStep( -1, false, academy ) == -1 && jkx::ArenaCycleStep( count, true, academy ) == -1;
}

constexpr bool ArenaCommandOrder( ) {
	// CG_Weapon_f uses the SP offset, while CG_WeaponClean_f takes
	// MP ordinals. Both reserve 1 for the saber/melee toggle.
	constexpr int numbered[] = { -1, 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 13, -1, -1, -1 };
	constexpr int clean[]	 = { -1, 2, 12, 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 13, -1 };
	for ( int number = 0; number <= 17; ++number ) {
		const int outcast = number == 13 ? 9 : number > 13 ? -1 : numbered[ number ];
		if ( jkx::ArenaSelection( true, false, number, true ) != numbered[ number ] ||
			 jkx::ArenaSelection( true, true, number, true ) != clean[ number ] ||
			 jkx::ArenaSelection( false, false, number, true ) != outcast ||
			 jkx::ArenaSelection( false, true, number, true ) != -1 ) {
			return false;
		}
	}
	return jkx::ArenaSelection( true, true, 1, false ) == 12 && jkx::ArenaSelection( true, false, 1, false ) == 12;
}

static_assert( ArenaCycleOrder( false ) && ArenaCycleOrder( true ) );
static_assert( ArenaCommandOrder( ) );
static_assert( jkx::AutoSwitchWeaponMP( true, 16 ) == jkx::weapon_t::WP_BRYAR_PISTOL );
static_assert( jkx::AutoSwitchWeaponMP( true, 15 ) == jkx::weapon_t::WP_CONCUSSION );
static_assert( jkx::AutoSwitchWeaponMP( true, 4 ) == jkx::weapon_t::WP_BLASTER_PISTOL );
static_assert( jkx::AutoSwitchWeaponMP( false, 13 ) == jkx::weapon_t::WP_DET_PACK );
static_assert( jkx::ConcussionPushJK3MP( 299.f ) == 201.f && jkx::ConcussionPushJK3MP( 300.f ) == 200.f );
static_assert( jkx::ConcussionPushJK3MP( 800.f ) == 150.f );
static_assert( jkx::FireRule( jkx::weapon_t::WP_DET_PACK, false, true, true ).fireTime == 1600 );
static_assert( jkx::FireRule( jkx::weapon_t::WP_DET_PACK, true, true, true ).fireTime == 400 );
static_assert( jkx::FireRule( jkx::weapon_t::WP_DET_PACK, false, true ).fireTime == 800 );
static_assert( jkx::FireRule( jkx::weapon_t::WP_TRIP_MINE, false, true, true ).fireTime == 800 );
static_assert( jkx::ShotCost( jkx::weapon_t::WP_DET_PACK, true ) == 0 );
static_assert( jkx::MinimumAmmo( jkx::weapon_t::WP_DISRUPTOR ) == 5 );
static_assert( jkx::MinimumAmmo( jkx::weapon_t::WP_DEMP2 ) == 6 );
static_assert( jkx::MinimumAmmo( jkx::weapon_t::WP_BOWCASTER ) == 5 );
static_assert( !jkx::WeaponSelectable( jkx::weapon_t::WP_FLECHETTE, 9, false ) );
static_assert( jkx::WeaponSelectable( jkx::weapon_t::WP_FLECHETTE, 10, false ) );
static_assert( !jkx::WeaponSelectable( jkx::weapon_t::WP_BLASTER, 1, false ) );
static_assert( jkx::WeaponSelectable( jkx::weapon_t::WP_BRYAR_PISTOL, -1, false ) );
static_assert( jkx::WeaponSelectable( jkx::weapon_t::WP_DET_PACK, 0, true ) );
static_assert( !jkx::WeaponSelectable( jkx::weapon_t::WP_ROCKET_LAUNCHER, 0, true ) );
static_assert( jkx::CanPullWeapon( 1, 0, 256, 3 ) && !jkx::CanPullWeapon( 1, 0, 256, 4 ) );
static_assert( jkx::CanPullWeapon( 2, 1, 256, 7 ) && !jkx::CanPullWeapon( 2, 1, 256, 8 ) );
static_assert( jkx::CanPullWeapon( 3, 2, 256, 10 ) && !jkx::CanPullWeapon( 3, 3, 256, 1 ) );
static_assert( !jkx::CanPullWeapon( 3, 0, 257, 1 ) );
static_assert( !jkx::TossQuantity( 0 ) && !jkx::TossQuantity( 2 ) && !jkx::TossQuantity( 12 ) );
static_assert( jkx::TossQuantity( 1 ) == 100 && jkx::TossQuantity( 8 ) == 3 && jkx::TossQuantity( 9 ) == 4 );
static_assert( !jkx::CanGrabToss( 5, 5, 1500, 1500 ) && jkx::CanGrabToss( 5, 5, 1500, 1501 ) &&
			   jkx::CanGrabToss( 5, 6, 1500, 0 ) );
static_assert( jkx::RemoveOnToss( 1, 200 ) && !jkx::RemoveOnToss( 9, 1 ) && jkx::RemoveOnToss( 10, 0 ) &&
			   !jkx::RemoveOnToss( 11, 0 ) );

static_assert( jkx::ThrowDefense( 1, true ) == 0 && jkx::ThrowDefense( 3, true ) == 2 );
static_assert( jkx::ThrowSpeed( 1, 0, 96 ) == 188 && jkx::ThrowSpeed( 1, 1, 96 ) == 16 );
static_assert( jkx::ThrowSpeed( 3, 1, 96 ) == 392 && jkx::ThrowSpeed( 3, 2, 96 ) == 85 );
static_assert( jkx::ThrowKnockdown( 3, 2, 128 ) && !jkx::ThrowKnockdown( 3, 3, 128 ) );
static_assert( !jkx::ThrowKnockdown( 2, 0, 96 ) && !jkx::ThrowKnockdown( 3, 1, 129 ) );
static_assert( jkx::ThrowKnockdownJK3MP( 3, 0, 128, false ) && !jkx::ThrowKnockdownJK3MP( 3, 0, 129, false ) );
static_assert( jkx::ThrowKnockdownJK3MP( 3, 1, 64, false ) && !jkx::ThrowKnockdownJK3MP( 3, 1, 65, false ) );
static_assert( jkx::ThrowKnockdownJK3MP( 3, 2, 0, false ) && !jkx::ThrowKnockdownJK3MP( 3, 2, 1, false ) );
static_assert( !jkx::ThrowKnockdownJK3MP( 3, 0, 64, true ) && !jkx::ThrowKnockdownJK3MP( 2, 0, 32, false ) );
static_assert( jkx::MindTrickDuration( 1 ) == 20000 && jkx::MindTrickDuration( 2 ) == 25000 &&
			   jkx::MindTrickDuration( 3 ) == 30000 && !jkx::MindTrickDuration( 0 ) );
static_assert( !jkx::MindTrickTarget( 1, false, true, true ) && jkx::MindTrickTarget( 1, true, false, false ) );
static_assert( jkx::MindTrickTarget( 2, false, true, false ) && !jkx::MindTrickTarget( 2, true, false, true ) );
static_assert( jkx::MindTrickTarget( 3, false, false, true ) && !jkx::MindTrickTarget( 3, true, true, false ) );
static_assert( ( ( jkx::MindTrickBit( 0 ) | jkx::MindTrickBit( 31 ) ) & ~jkx::MindTrickBit( 0 ) ) == 0x80000000u );
static_assert( !jkx::MindTrickBit( -1 ) && !jkx::MindTrickBit( 32 ) );

static_assert( !jkx::SaberLockMode( false, false ) );
static_assert( jkx::SaberLockMode( true, false ) );
static_assert( jkx::SaberLockMode( false, true ) );

// Both owners can test the same strike on consecutive ticks until contact.
constexpr bool CheckMutualSweep( ) {
	int idleWound = 0;
	for ( int t = 20288; t <= 20384; t += 16 ) {
		if ( jkx::SaberTraceDamage( jkx::LS_A_R2L, 2, t, 0, idleWound ) != 60 ) {
			return false;
		}
	}
	const int wound = jkx::SaberWoundUntil( 20384, true );
	return jkx::SaberTraceDamage( jkx::LS_A_R2L, 2, 20400, wound, idleWound ) == 5 &&
		   jkx::SaberTraceDamage( jkx::LS_A_R2L, 2, 20416, wound, idleWound ) == 0;
}

static_assert( CheckMutualSweep( ) );
static_assert( jkx::UnblockableCut( jkx::LS_A_JUMP_T__B_ ) && jkx::UnblockableCut( jkx::LS_A_BACKSTAB ) &&
			   !jkx::UnblockableCut( jkx::LS_A_T2B ) );
static_assert( jkx::SaberBounceReturn( jkx::SABER_T ) == jkx::LS_R_BL2TR );
static_assert( jkx::SaberBounceReturn( jkx::SABER_BR ) == jkx::LS_R_TL2BR );
static_assert( jkx::SaberBounceReturn( jkx::SABER_BL ) == jkx::LS_R_TR2BL );
static_assert( !jkx::CanDropHeldSaber( true ) );
static_assert( jkx::CanDropHeldSaber( false ) );
#include "src/game/jkx/mp/SaberThrow.h"
#include "src/game/jkx/mp/SaberFacing.h"

#include <cstdio>
#include <cstring>

static bool CheckTrooperSight( ) {
	if ( strcmp( jkx::JetPackAnim( -151, 0 ), "BOTH_FORCEJUMPBACK1" ) ||
		 strcmp( jkx::JetPackAnim( -150, 0 ), "BOTH_FORCEJUMP1" ) ||
		 strcmp( jkx::JetPackAnim( -200, 300 ), "BOTH_FORCEJUMPBACK1" ) ||
		 strcmp( jkx::JetPackAnim( -200, 301 ), "BOTH_FORCEJUMPRIGHT1" ) ||
		 strcmp( jkx::JetPackAnim( 99, -151 ), "BOTH_FORCEJUMPLEFT1" ) ||
		 strcmp( jkx::JetPackAnim( 0, -150 ), "BOTH_FORCEJUMP1" ) || !jkx::ForceJumpingAnim( "BOTH_FORCEINAIRLEFT1" ) ||
		 !jkx::ForceJumpingAnim( "BOTH_FORCELANDRIGHT1" ) || jkx::ForceJumpingAnim( "BOTH_JUMP1" ) ) {
		return false;
	}
	using jk2::notice_t;
	using jk2::blockedShot_t;
	return jk2::SleepShuffle( 0, -1, -1 ) == jk2::sleepAction_t::STIR &&
		   jk2::SleepShuffle( 2000, 4000, 2000 ) == jk2::sleepAction_t::WAIT &&
		   jk2::SleepShuffle( 2001, 4000, 2000 ) == jk2::sleepAction_t::CHECK_SIGHT &&
		   jk2::SleepShuffle( 4000, 4000, 4001 ) == jk2::sleepAction_t::WAIT &&
		   jk2::SleepShuffle( 4001, 4000, 4001 ) == jk2::sleepAction_t::STIR &&
		   jk2::ResolveBlockedShot( false, false, true, false, false ) == blockedShot_t::DUCK_SQUADMATE &&
		   jk2::ResolveBlockedShot( false, false, true, false, true ) == blockedShot_t::SEEK_CLEAR_SHOT &&
		   jk2::ResolveBlockedShot( false, false, false, false, false ) == blockedShot_t::SEEK_CLEAR_SHOT &&
		   jk2::ResolveBlockedShot( true, false, true, false, false ) == blockedShot_t::STAND &&
		   jk2::RateTrooperSight( 0.05f, 1, 1, 0.05f, 0, 0, 0, false ) == notice_t::NONE &&
		   jk2::RateTrooperSight( 0.05f, 0, 0, 0.1f, 0, 0, 0, false ) == notice_t::REALIZED &&
		   jk2::RateTrooperSight( 0.5f, 1, 1, 0.5f, 0, 0, 0, false ) == notice_t::CAUTIOUS &&
		   jk2::RateTrooperSight( 0.5f, 1, 1, 0.5f, 0, 0.2f, 0, false ) == notice_t::REALIZED &&
		   jk2::RateTrooperSight( 0.5f, 1, 1, 0.5f, 0, -1, 0, false ) == notice_t::NONE &&
		   jk2::RateTrooperSight( 0.5f, 1, 1, 0.5f, 1, 0, 0, false ) == notice_t::REALIZED &&
		   jk2::RateTrooperSight( 0.5f, 0, 0, 0.5f, 0, 0, 0, true ) == notice_t::NONE &&
		   jk2::InTrooperFiringCone( 9810, 0 ) && !jk2::InTrooperFiringCone( 10000, 0 ) &&
		   jk2::InTrooperFiringCone( 1000000, 0.51f );
}

static bool CheckShieldDamage( int damage, int shield, int maxHealth, int expectedHealth, int expectedShield ) {
	const jkx::shieldDamage_t result = jkx::SplitShieldDamage( damage, shield, maxHealth );
	if ( result.healthDamage == expectedHealth && result.shieldSpent == expectedShield ) {
		return true;
	}
	std::fprintf( stderr, "JK2 shield damage (%d, %d, %d) gave health %d and shield %d, expected %d and %d\n", damage,
				  shield, maxHealth, result.healthDamage, result.shieldSpent, expectedHealth, expectedShield );
	return false;
}

struct IdleDraws {
	int	 values[ 3 ];
	int	 bounds[ 3 ];
	int	 count;
	bool valid;

	int RandomInt( int bound ) {
		if ( count >= 3 || bounds[ count ] != bound ) {
			valid = false;
			return 0;
		}
		return values[ count++ ];
	}

	int operator( )( int bound ) {
		return RandomInt( bound );
	}
};

static_assert( jkx::ShySpawn( 2048, false ) && !jkx::ShySpawn( 2048, true ) && !jkx::ShySpawn( 0, false ) );
static_assert( jkx::ShySpawnInView( -80, 64 ) && !jkx::ShySpawnInView( 81, 0 ) && !jkx::ShySpawnInView( 0, -65 ) );
static_assert( jkx::ShySpawnTooClose( 128 * 128 ) && !jkx::ShySpawnTooClose( 128 * 128 + 1 ) );
static_assert( !jkx::SafeSpawn( jkx::gameVariant_t::JK2SP, 4096 ) &&
			   jkx::SafeSpawn( jkx::gameVariant_t::JK3SP, 4096 ) &&
			   !jkx::SafeSpawn( jkx::gameVariant_t::JK3MP, 4096 ) );
static_assert( !jkx::BlocksSafeSpawn( 64 * 64, true, 1 ) && jkx::BlocksSafeSpawn( 64 * 64 - 1, true, 1 ) &&
			   !jkx::BlocksSafeSpawn( 0, true, 0 ) && jkx::BlocksSafeSpawn( 0, true, -1 ) &&
			   jkx::BlocksSafeSpawn( 0, false, 0 ) );
static_assert( jkx::CheckSpawnBody( jkx::gameVariant_t::JK2SP, 0, true ) &&
			   !jkx::CheckSpawnBody( jkx::gameVariant_t::JK3SP, 0, true ) &&
			   !jkx::CheckSpawnBody( jkx::gameVariant_t::JK2SP, 64, false ) &&
			   !jkx::CheckSpawnBody( jkx::gameVariant_t::JK3SP, 64, false ) );
static_assert( jkx::SpawnDelayTime( jkx::gameVariant_t::JK2SP, 1.0625f ) == 1000 &&
			   jkx::SpawnDelayTime( jkx::gameVariant_t::JK3SP, 1.0625f ) == 1063 );
static_assert( jkx::SpawnRetryTime( 0 ) == 500 && jkx::SpawnRetryTime( -1 ) == -1 &&
			   jkx::SpawnRetryTime( 0.125f ) == 125 );

static bool CheckCampaignStarts( ) {
	jkx::campaignStarts_t starts;
	IdleDraws			  draws = { { 0, 1, 0 }, { 2, 2, 2 }, 0, true };
	if ( starts.Select( draws ) != -1 ) {
		return false;
	}
	starts.Consider( 2, true, 0, false );
	starts.Consider( 3, false, 100, true );
	if ( starts.Select( draws ) != -1 ) {
		return false;
	}
	starts.Consider( 4, false, 25, false );
	if ( starts.Select( draws ) != 4 || draws.count ) {
		return false;
	}
	starts.Consider( 5, false, 25, false );
	if ( starts.Select( draws ) != 5 || draws.count != 2 ) {
		return false;
	}
	starts.Consider( 6, false, 1, true );
	if ( starts.Select( draws ) != 4 || draws.count != 3 || !draws.valid ) {
		return false;
	}
	jkx::campaignStarts_t blocked;
	blocked.Consider( 8, false, 4, true );
	blocked.Consider( 9, false, 1, true );
	if ( blocked.Select( draws ) != 8 ) {
		return false;
	}
	for ( int i = 0; i < 129; ++i ) {
		blocked.Consider( 10 + i, false, 9, false );
	}
	IdleDraws last = { { 127 }, { 128 }, 0, true };
	return blocked.Select( last ) == 137 && last.valid && last.count == 1;
}

static bool CheckSquadPointChoices( ) {
	using namespace jk2;
	using jkx::weapon_t;
	if ( AllowsSquadWeapon( weapon_t::WP_SABER ) || AllowsSquadWeapon( weapon_t::WP_THERMAL ) ||
		 AllowsSquadWeapon( weapon_t::WP_DISRUPTOR ) || !AllowsSquadWeapon( weapon_t::WP_BLASTER ) ||
		 !AllowsSquadWeapon( weapon_t::WP_BRYAR_PISTOL ) || !AllowsSquadWeapon( weapon_t::WP_NONE ) ) {
		return false;
	}
	if ( jkx::SquadEnemyContact( 7100, 100, true ) != jkx::enemyContact_t::ENGAGED ||
		 jkx::SquadEnemyContact( 7101, 100, true ) != jkx::enemyContact_t::SCOUT ||
		 jkx::SquadEnemyContact( 180101, 100, true ) != jkx::enemyContact_t::DISSOLVE ||
		 jkx::SquadEnemyContact( 10100, 100, false ) != jkx::enemyContact_t::ENGAGED ||
		 jkx::SquadEnemyContact( 10101, 100, false ) != jkx::enemyContact_t::SCOUT ||
		 jkx::SquadEnemyContact( 180100, 100, false ) != jkx::enemyContact_t::SCOUT ||
		 jkx::SquadEnemyContact( 180101, 100, false ) != jkx::enemyContact_t::DISSOLVE ||
		 jkx::SquadEnemyContact( 180101, 180100, false ) != jkx::enemyContact_t::ENGAGED ) {
		return false;
	}
	bool retreat = false;
	if ( UnderFirePointFlags( weapon_t::WP_BLASTER, 0, 11, RANK_CREWMAN, retreat ) != CP_COVER || retreat ||
		 UnderFirePointFlags( weapon_t::WP_BLASTER, 0, 10, RANK_CREWMAN, retreat ) !=
			 ( CP_COVER | CP_FLEE | CP_AVOID | CP_RETREAT ) ||
		 !retreat || UnderFirePointFlags( weapon_t::WP_BLASTER, 0, 10, RANK_ENSIGN, retreat ) != CP_COVER || retreat ||
		 UnderFirePointFlags( weapon_t::WP_SABER, 256 * 256, 11, RANK_CREWMAN, retreat ) != CP_ANY || retreat ||
		 UnderFirePointFlags( weapon_t::WP_SABER, 255 * 255, 11, RANK_ENSIGN, retreat ) !=
			 ( CP_AVOID_ENEMY | CP_COVER | CP_AVOID | CP_RETREAT ) ||
		 retreat ) {
		return false;
	}
	if ( RetreatPointPass( 513 * 513, true, true, false ) != 0 ||
		 RetreatPointPass( 513 * 513, true, true, true ) != 4 || RetreatPointPass( 100, true, true, true ) != 1 ||
		 RetreatPointPass( 100, true, false, true ) != 2 || RetreatPointPass( 100, false, true, true ) != 3 ) {
		return false;
	}
	IdleDraws draw	  = { { 3 }, { 4 }, 0, true };
	const int officer = SquadPointFlags( true, 12, 5, draw );
	if ( officer != ( CP_CLEAR | CP_COVER | CP_RETREAT | CP_AVOID | CP_SAFE ) || draw.count ) {
		return false;
	}
	if ( SquadPointFlags( false, 12, 5, draw ) != ( CP_CLEAR | CP_COVER | CP_FLANK | CP_APPROACH_ENEMY ) ||
		 !draw.valid || draw.count != 1 ) {
		return false;
	}
	return RelaxPointFlags( CP_CLEAR | CP_COVER ) == ( CP_CLEAR | CP_DUCK ) &&
		   RelaxPointFlags( CP_CLEAR | CP_DUCK ) == CP_CLEAR && RelaxPointFlags( CP_CLEAR ) == CP_ANY &&
		   EnemyMorale( 20, weapon_t::WP_BRYAR_PISTOL ) == 8 && EnemyMorale( 100, weapon_t::WP_SABER ) == -5;
}

static bool CheckQuadrantChoices( ) {
	using namespace jkx;
	const saberMoveName_t outcomes[][ 3 ] = {
		{ LS_A_BR2TL, LS_T1_BR_TR, LS_A_R2L }, { LS_A_R2L, LS_T1__R_T_, LS_A_L2R },
		{ LS_A_R2L, LS_A_TR2BL, LS_T1_TR_BR }, { LS_NONE, LS_NONE, LS_NONE },
		{ LS_A_L2R, LS_A_TL2BR, LS_T1_TL_BL }, { LS_A_L2R, LS_T1__L_T_, LS_A_R2L },
		{ LS_A_BL2TR, LS_T1_BL_TL, LS_A_L2R } };
	for ( int quadrant = SABER_BR; quadrant < SABER_B; ++quadrant ) {
		if ( quadrant == SABER_T ) {
			continue;
		}
		for ( int choice = 0; choice < 3; ++choice ) {
			IdleDraws draw = { { choice, choice == 2 }, { 3, 2 }, 0, true };
			if ( jk2::JediAttackFromQuad( draw, static_cast<saberQuadrant_t>( quadrant ), jk2::RANK_LT ) !=
					 outcomes[ quadrant ][ choice ] ||
				 !draw.valid || draw.count != ( choice == 0 ? 1 : 2 ) ) {
				return false;
			}
		}
	}
	IdleDraws overhead = { { 0, 1 }, { 2, 2 }, 0, true };
	IdleDraws fast	   = { { 0, 0, 1 }, { 1, 1, 2 }, 0, true };
	IdleDraws styles   = { { 0, 1, 4 }, { 2, 3, 5 }, 0, true };
	if ( jk2::JediUsesAttackQuadrant( fast, 1, jk2::RANK_ENSIGN ) ||
		 !jk2::JediUsesAttackQuadrant( fast, 1, jk2::RANK_LT_JG ) ||
		 jk2::JediUsesAttackQuadrant( styles, 2, jk2::RANK_LT ) ||
		 !jk2::JediUsesAttackQuadrant( styles, 3, jk2::RANK_LT ) ||
		 !jk2::JediUsesAttackQuadrant( styles, 5, jk2::RANK_LT ) || !fast.valid || fast.count != 3 || !styles.valid ||
		 styles.count != 3 ) {
		return false;
	}
	IdleDraws bottom = { { 0, jk2::RANK_LT_JG }, { jk2::RANK_LT + 1, jk2::RANK_LT + 1 }, 0, true };
	return jk2::JediAttackFromQuad( overhead, SABER_T, jk2::RANK_LT ) == LS_A_TR2BL &&
		   jk2::JediAttackFromQuad( overhead, SABER_T, jk2::RANK_LT ) == LS_A_T2B &&
		   jk2::JediAttackFromQuad( bottom, SABER_B, jk2::RANK_ENSIGN ) == LS_NONE &&
		   jk2::JediAttackFromQuad( bottom, SABER_B, jk2::RANK_LT ) == LS_NONE &&
		   jk2::JediAttackFromQuad( bottom, SABER_B, jk2::RANK_LT ) == LS_A_LUNGE && overhead.valid &&
		   overhead.count == 2 && bottom.valid && bottom.count == 2;
}

static bool CheckRearAttacks( ) {
	using namespace jkx;
	IdleDraws lunge = { { 0, 2, 0 }, { 3, 5, 5 }, 0, true };
	if ( jk2::JediPositionalLunge( lunge, 1, jk2::RANK_ENSIGN, false ) ||
		 !jk2::JediPositionalLunge( lunge, 1, jk2::RANK_LT_JG, false ) ||
		 !jk2::JediPositionalLunge( lunge, 4, jk2::RANK_LT, true ) || !lunge.valid || lunge.count != 3 ) {
		return false;
	}
	IdleDraws ranges = { { 3, 4, 3 }, { 5, 5, 5 }, 0, true };
	if ( jk2::JediRearTraceRange( ranges, 3, jk2::RANK_LT, false, false, 40000, true, false ) != 0 ||
		 jk2::JediRearTraceRange( ranges, 3, jk2::RANK_LT, false, false, 40001, true, false ) != 100 ||
		 jk2::JediRearTraceRange( ranges, 5, jk2::RANK_LT, true, false, 16385, false, false ) != 128 ||
		 jk2::JediRearTraceRange( ranges, 2, jk2::RANK_LT, false, false, 40001, false, false ) != 164 ||
		 !ranges.valid || ranges.count != 3 ) {
		return false;
	}
	IdleDraws dead = { { 3, 3, 3 }, { 5, 5, 5 }, 0, true };
	if ( jk2::JediRearTraceRange( dead, 3, jk2::RANK_LT, false, false, 1, true, true ) != 100 ||
		 jk2::JediRearTraceRange( dead, 5, jk2::RANK_LT, true, false, 1, false, true ) != 128 ||
		 jk2::JediRearTraceRange( dead, 2, jk2::RANK_LT, false, false, 1, false, true ) != 164 || !dead.valid ||
		 dead.count != 3 ) {
		return false;
	}
	IdleDraws choices = { { 3, 0 }, { 4, 4 }, 0, true };
	if ( jk2::JediPickBackStab( choices, 5, true, false, false, true ) != LS_A_BACKSTAB ||
		 jk2::JediPickBackStab( choices, 4, false, true, true, false ) != LS_A_BACKSTAB ||
		 jk2::JediPickBackStab( choices, 4, false, true, false, true ) != LS_A_BACK_CR ||
		 jk2::JediPickBackStab( choices, 4, false, true, false, true ) != LS_A_BACKSTAB ||
		 jk2::JediPickBackStab( choices, 2, false, false, false, false ) != LS_A_BACK ||
		 jk2::JediPickBackStab( choices, 3, false, false, false, true ) != LS_A_BACKSTAB || !choices.valid ||
		 choices.count != 2 ) {
		return false;
	}
	IdleDraws draws = { { 2, 0, 1 }, { 3, 2, 2 }, 0, true };
	// The runtime resolves strike endpoints and clip spelling from the move table.
	if ( saberMoveData[ LS_A_T2B ].startQuad != SABER_T || saberMoveData[ LS_A_T2B ].endQuad != SABER_B ||
		 saberMoveData[ LS_A_TR2BL ].startQuad != SABER_TR || saberMoveData[ LS_A_TR2BL ].endQuad != SABER_BL ||
		 saberMoveData[ LS_A_R2L ].startQuad != SABER_R || strcmp( saberMoveData[ LS_A_R2L ].anim, "BOTH_A1__R__L" ) ) {
		return false;
	}
	for ( int i = LS_A_BACKSTAB; i <= LS_A_JUMP_T__B_; ++i ) {
		const char *clip = saberMoveData[ i ].anim;
		if ( SpecialSaberPower( clip, 500, 500, 1200, strcmp ) != 3 ||
			 SpecialSaberPower( clip, 1199, 500, 1200, strcmp ) != 3 ||
			 SpecialSaberPower( clip, 1200, 500, 1200, strcmp ) != 3 ) {
			return false;
		}
	}
	for ( int i = LS_A_FLIP_STAB; i <= LS_A_FLIP_SLASH; ++i ) {
		const char *clip = saberMoveData[ i ].anim;
		if ( SpecialSaberPower( clip, 799, 500, 1200, strcmp ) != 0 ||
			 SpecialSaberPower( clip, 800, 500, 1200, strcmp ) != 3 ||
			 SpecialSaberPower( clip, 899, 500, 1200, strcmp ) != 3 ||
			 SpecialSaberPower( clip, 900, 500, 1200, strcmp ) != 0 ) {
			return false;
		}
	}
	if ( jk2::JediAllowsLocomotion( LS_A_BACKSTAB, 700 ) || jk2::JediAllowsLocomotion( LS_A_BACK, 1 ) ||
		 jk2::JediAllowsLocomotion( LS_A_BACK_CR, 200 ) || jk2::JediAllowsLocomotion( LS_A_LUNGE, 500 ) ||
		 !jk2::JediAllowsLocomotion( LS_A_LUNGE, 501 ) || !jk2::JediAllowsLocomotion( LS_A_R2L, 300 ) ) {
		return false;
	}
	return jk2::JediRearAttack( draws, 1, jk2::RANK_LT_JG, false, -0.9f, 100, false, true, true ) == LS_A_BACKSTAB &&
		   jk2::JediRearAttack( draws, 1, jk2::RANK_ENSIGN, false, -1, 100, false, true, true ) == LS_NONE &&
		   jk2::JediRearAttack( draws, 5, jk2::RANK_LT, true, -1, 100, false, true, false ) == LS_NONE &&
		   jk2::JediRearAttack( draws, 5, jk2::RANK_LT, true, -1, 100, false, true, true ) == LS_A_BACKSTAB &&
		   jk2::JediRearAttack( draws, 5, jk2::RANK_LT, true, -5, 100, true, false, false ) == LS_A_BACK_CR &&
		   jk2::JediRearAttack( draws, 5, jk2::RANK_LT, true, -5, 100, true, false, false ) == LS_NONE &&
		   jk2::JediRearAttack( draws, 3, jk2::RANK_LT, false, -0.5f, 100, false, true, true ) == LS_A_BACK &&
		   jk2::JediRearAttack( draws, 1, jk2::RANK_LT, false, -1, 16384, false, false, true ) == LS_NONE &&
		   draws.valid && draws.count == 3;
}

static bool CheckRoamAggression( ) {
	using jkx::weapon_t;
	for ( int number = int( weapon_t::WP_BRYAR_PISTOL ); number <= int( weapon_t::WP_ROCKET_LAUNCHER ); ++number ) {
		const weapon_t weapon = static_cast<weapon_t>( number );
		if ( jkx::JediRoamAggression( weapon, false, 256, 100, 100, false ) != 0 ||
			 jkx::JediRoamAggression( weapon, false, 255, 101, 100, false ) != 1 ||
			 jkx::JediRoamAggression( weapon, false, 256, 99, 100, false ) != 1 ||
			 jkx::JediRoamAggression( weapon, false, 255, 99, 100, false ) != 2 ) {
			return false;
		}
	}
	const weapon_t academyWeapons[] = { weapon_t::WP_BLASTER_PISTOL, weapon_t::WP_CONCUSSION };
	for ( weapon_t weapon : academyWeapons ) {
		if ( jkx::JediRoamAggression( weapon, false, 255, 99, 100, false ) != 0 ||
			 jkx::JediRoamAggression( weapon, false, 255, 99, 100, true ) != 2 ) {
			return false;
		}
	}
	return jkx::JediRoamAggression( weapon_t::WP_THERMAL, false, 0, 0, 100, false ) == 0 &&
		   jkx::JediRoamAggression( weapon_t::WP_SABER, true, 256, 100, 100, false ) == 1 &&
		   jkx::JediRoamAggression( weapon_t::WP_SABER, false, 256, 100, 100, false ) == 2 &&
		   jk2::RangedAttackDebounce( weapon_t::WP_BOT_LASER, false, 0 ) == 2000 &&
		   jk2::RangedAttackDebounce( weapon_t::WP_BRYAR_PISTOL, false, 2 ) == 1000 &&
		   jk2::RangedAttackDebounce( weapon_t::WP_BLASTER, true, 1 ) == 1000 &&
		   jk2::RangedAttackDebounce( weapon_t::WP_ROCKET_LAUNCHER, false, 2 ) == 1500;
}

static bool CheckAttackVoice( ) {
	IdleDraws stance  = { { 0 }, { 6 }, 0, true };
	IdleDraws equal	  = { { 1, 29 }, { 6, 311 }, 0, true };
	IdleDraws silent  = { { 1, 30, 1 }, { 6, 311, 4 }, 0, true };
	IdleDraws wounded = { { 5, 30, 0 }, { 6, 311, 4 }, 0, true };
	IdleDraws healthy = { { 5, 310, 0 }, { 6, 311, 4 }, 0, true };
	return !jk2::JediAttackVoice( stance, 5, 29, 300 ) && stance.valid && stance.count == 1 &&
		   !jk2::JediAttackVoice( equal, 5, 29, 300 ) && equal.valid && equal.count == 2 &&
		   !jk2::JediAttackVoice( silent, 5, 29, 300 ) && silent.valid && silent.count == 3 &&
		   jk2::JediAttackVoice( wounded, 5, 29, 300 ) && wounded.valid && wounded.count == 3 &&
		   jk2::JediAttackVoice( healthy, 5, 300, 300 ) && healthy.valid && healthy.count == 3;
}

static bool CheckThrowRelease( ) {
	return jk2::JediThrowStrength( true, 1, 90 ) == 30 && jk2::JediThrowStrength( true, 2, 90 ) == 30 &&
		   jk2::JediThrowStrength( true, 3, 500 ) == 200 && jk2::JediThrowStrength( false, 1, 50 ) == 50 &&
		   jk2::JediThrowStrength( false, 2, 50 ) == 150 && jk2::JediThrowStrength( false, 3, 500 ) == 100 &&
		   !jk2::JediReleaseThrow( 1000, 3, true, false, false ) &&
		   jk2::JediReleaseThrow( 1001, 3, true, false, false ) &&
		   !jk2::JediReleaseThrow( 1001, 2, false, false, false ) &&
		   jk2::JediReleaseThrow( 1001, 1, false, false, false ) &&
		   jk2::JediReleaseThrow( 1001, 2, false, true, false ) && jk2::JediReleaseThrow( 1001, 3, false, false, true );
}

static bool CheckReflectionAim( ) {
	for ( int skill = 0; skill <= 3; ++skill ) {
		if ( jk2::CanReflectMissile( jkx::weapon_t::WP_DEMP2, skill ) != ( skill == 0 ) ||
			 jk2::CanReflectMissile( jkx::weapon_t::WP_FLECHETTE, skill ) != ( skill == 0 ) ||
			 jk2::CanReflectMissile( jkx::weapon_t::WP_BOWCASTER, skill ) != ( skill < 2 ) ||
			 jk2::CanReflectMissile( jkx::weapon_t::WP_REPEATER, skill ) != ( skill < 2 ) ||
			 !jk2::CanReflectMissile( jkx::weapon_t::WP_BLASTER, skill ) ) {
			return false;
		}
	}
	IdleDraws rankOne = { { 0, 1 }, { 2, 2 }, 0, true };
	IdleDraws high	  = { { 1, 0, 1 }, { 4, 4, 2 }, 0, true };
	IdleDraws miss	  = { { 0, 0 }, { 4, 2 }, 0, true };
	if ( jk2::ReflectSaberBolt( rankOne, 0 ) || jk2::ReflectSaberBolt( rankOne, 1 ) ||
		 !jk2::ReflectSaberBolt( rankOne, 1 ) || !rankOne.valid || rankOne.count != 2 ||
		 !jk2::ReflectSaberBolt( high, 2 ) || !jk2::ReflectSaberBolt( high, 3 ) || !high.valid || high.count != 3 ||
		 jk2::ReflectSaberBolt( miss, 2 ) || !miss.valid || miss.count != 2 ) {
		return false;
	}
	IdleDraws draws = { { 1, 0 }, { 4, 4 }, 0, true };
	return !jk2::AimReflectedBolt( draws, 1 ) && jk2::AimReflectedBolt( draws, 3 ) && draws.count == 0 &&
		   !jk2::AimReflectedBolt( draws, 2 ) && jk2::AimReflectedBolt( draws, 2 ) && draws.valid && draws.count == 2;
}

static bool CheckPursuitSpeech( ) {
	IdleDraws cooldown = { { 0, 0, 0 }, { 4, 4, 4 }, 0, true };
	IdleDraws gloat	   = { { 1, 0, 2 }, { 4, 4, 3 }, 0, true };
	if ( jk2::JediHitGloat( cooldown, 2000, 2000, 0, 0 ) || jk2::JediHitGloat( cooldown, 2000, 0, 2000, 0 ) ||
		 jk2::JediHitGloat( cooldown, 2000, 0, 0, 1000 ) || !cooldown.valid || cooldown.count != 3 ||
		 jk2::JediHitGloat( gloat, 2000, 0, 0, 0 ) || jk2::JediHitGloat( gloat, 2000, 1999, 1999, 999 ) != 3 ||
		 !gloat.valid || gloat.count != 3 ) {
		return false;
	}
	IdleDraws draws		  = { { 0, 0, 2 }, { 11, 11, 3 }, 0, true };
	int		  sightChecks = 0;

	if ( jk2::JediPursuitSpeech(
			 draws,
			 [ &sightChecks ]( ) {
				 ++sightChecks;
				 return false;
			 },
			 384, false, 10, 0, 0 ) != 0 ||
		 draws.count || sightChecks ) {
		return false;
	}
	if ( jk2::JediPursuitSpeech(
			 draws,
			 []( ) {
				 return false;
			 },
			 385, false, 10, 0, 0 ) != -1 ||
		 jk2::JediPursuitSpeech(
			 draws,
			 []( ) {
				 return true;
			 },
			 385, false, 10, 0, 0 ) != 3 ||
		 !draws.valid || draws.count != 3 ) {
		return false;
	}
	draws = { { 0, 0, 1 }, { 11, 11, 3 }, 0, true };
	return !jk2::JediPursuitSpeech(
			   draws,
			   []( ) {
				   return true;
			   },
			   383, true, 10, 0, 0 ) &&
		   jk2::JediPursuitSpeech(
			   draws,
			   []( ) {
				   return false;
			   },
			   383, true, 10, 0, 0 ) == 2 &&
		   draws.valid && draws.count == 3;
}

static bool CheckBattleTaunts( ) {
	IdleDraws grip = { { 2, 0, 0 }, { 3, 3, 3 }, 0, true };
	if ( jk2::JediGripTaunt( grip, 100, 100, 0, 0 ) || jk2::JediGripTaunt( grip, 100, 0, 100, 0 ) ||
		 jk2::JediGripTaunt( grip, 100, 0, 0, 100 ) || grip.count != 0 ||
		 jk2::JediGripTaunt( grip, 101, 100, 99, 99 ) != 3 || grip.count != 1 || !grip.valid ) {
		return false;
	}
	using jk2::jediTauntResponse_t;
	if ( jk2::JediTauntResponse( 64, false, 3000 ) != jediTauntResponse_t::ATTACK ||
		 jk2::JediTauntResponse( 65, true, 2000 ) != jediTauntResponse_t::WAIT ||
		 jk2::JediTauntResponse( 65, true, 1999 ) != jediTauntResponse_t::IGNITE ||
		 jk2::JediTauntResponse( 65, false, 1999 ) != jediTauntResponse_t::WAIT ) {
		return false;
	}
	IdleDraws blocked = { { 0, 12000, 0 }, { 4, 12001, 5001 }, 0, true };
	if ( jkx::JediTauntEvent( blocked, 10, 0, 0, 0, false, false, true ) ||
		 jkx::JediChatterDelay( blocked, true ) != 20000 || jkx::JediChatterDelay( blocked, false ) != 5000 ||
		 !blocked.valid || blocked.count != 3 ) {
		return false;
	}
	IdleDraws draws = { { 0, 2, 0 }, { 4, 3, 4 }, 0, true };
	if ( jkx::JediTauntEvent( draws, 10, 10, 0, 0, false, false ) || draws.count != 0 ||
		 jkx::JediTauntEvent( draws, 11, 10, 0, 0, false, false ) != 3 || draws.count != 2 ) {
		return false;
	}
	if ( jkx::JediTauntEvent( draws, 10, 0, 10, 0, false, false ) || !draws.valid || draws.count != 3 ) {
		return false;
	}
	draws = { { 0, 0, 0 }, { 4, 4, 4 }, 0, true };
	return !jkx::JediTauntEvent( draws, 10, 0, 0, 10, false, false ) &&
		   !jkx::JediTauntEvent( draws, 10, 0, 0, 0, true, false ) &&
		   jkx::JediTauntEvent( draws, 10, 0, 0, 0, true, true ) == 1 && draws.valid && draws.count == 3;
}

static bool CheckIdleDecisions( ) {
	using jk2::jediIdle_t;
	IdleDraws rolls = { { 0, 0, 0 }, { 19, 6, 2 }, 0, true };
	if ( jk2::JediCombatIdle( rolls, 63, 10, false, false, true, true, false, false ) != jediIdle_t::NONE ||
		 jk2::JediCombatIdle( rolls, 300, 10, false, false, true, true, true, false ) != jediIdle_t::NONE ||
		 jk2::JediCombatIdle( rolls, 300, 10, false, false, true, true, false, true ) != jediIdle_t::NONE ||
		 rolls.count != 0 ) {
		return false;
	}
	if ( jk2::JediCombatIdle( rolls, 201, 3, false, false, true, true, false, false ) !=
			 jediIdle_t::LOWER_AND_GESTURE ||
		 rolls.count != 3 || !rolls.valid ) {
		return false;
	}
	rolls.count = 0;
	if ( jk2::JediCombatIdle( rolls, 201, 3, false, true, true, true, false, false ) != jediIdle_t::LOWER_AND_VOICE ||
		 rolls.count != 2 ) {
		return false;
	}
	rolls.count = 0;
	return jk2::JediCombatIdle( rolls, 200, 3, false, true, true, true, false, false ) == jediIdle_t::VOICE &&
		   rolls.count == 1 && rolls.valid;
}

static bool CheckWeaponNumbers( ) {
	using namespace jkx;
	static_assert( CycleWeaponSP( 13, true, false ) == 1 && CycleWeaponSP( 1, false, false ) == 13 );
	static_assert( CycleWeaponSP( 8, true, true ) == 13 && CycleWeaponSP( 9, false, true ) == 13 );
	static_assert( DirectedWeaponNumberSP( 1, false, false, false ) == 13 );
	static_assert( DirectedWeaponNumberSP( 1, true, false, true ) == 17 );
	static_assert( DirectedWeaponNumberSP( 1, true, false, false ) == 14 );
	static_assert( CycleExplosiveSP( 2 ) == 10 && CycleExplosiveSP( 10 ) == 11 && CycleExplosiveSP( 12 ) == 10 );
	static_assert( WeaponSelectableSP( 12, false, true, 0, 1, false, false ) );
	static_assert( !WeaponSelectableSP( 12, true, false, 1, 0, false, false ) );
	static_assert( !WeaponSelectableSP( 3, true, true, 2, 1, true, true ) );
	static_assert( WeaponSelectableSP( 3, true, true, 2, 1, true, false ) );
	static_assert( !WeaponSelectableSP( 4, true, true, 10, 5, true, false ) );
	static_assert( !WeaponSelectableSP( 3, false, true, 0, 1, false, false ) );
	static_assert( !SelectionReadySP( 1199, 1000, false ) && SelectionReadySP( 1200, 1000, false ) );
	static_assert( !SelectionReadySP( 1499, 1000, true ) && SelectionReadySP( 1500, 1000, true ) );
	static_assert( SelectionTimeSP( 1000, 1000, 999 ) == 1000 );
	static_assert( SelectionTimeSP( 1000, 1001, 0 ) == 1130 );
	static_assert( SelectionTimeSP( 1000, 0, 1001 ) == 1130 );
	static_assert( !TuskenAttackAnimDamage( 1, 300, 1000 ) && TuskenAttackAnimDamage( 1, 301, 1000 ) );
	static_assert( TuskenAttackAnimDamage( 2, 699, 1000 ) && !TuskenAttackAnimDamage( 2, 700, 1000 ) );
	static_assert( !TuskenAttackAnimDamage( 3, 100, 1000 ) && TuskenAttackAnimDamage( 3, 101, 1000 ) );
	static_assert( TuskenAttackAnimDamage( 4, 499, 1000 ) && !TuskenAttackAnimDamage( 4, 500, 1000 ) );
	static_assert( !StaffKnockdown( false, 19, false ) && StaffKnockdown( false, 20, false ) );
	static_assert( StaffKnockdown( false, 5, true ) && !StaffKnockdown( true, 17, true ) );
	static_assert( StaffKnockdown( true, 18, false ) );
	static_assert( StaffFall( true, 1.0f ) == 4 && StaffFall( false, 0.2f ) == 2 && StaffFall( false, 0.21f ) == 3 );
	static_assert( StaffGetUpLead( 0 ) == 0 && StaffGetUpLead( 1 ) == 100 );
	static_assert( StaffGetUpLead( 2 ) == 200 && StaffGetUpLead( 3 ) == 400 );
	static_assert( jkx::ProtectDamage( 1, 1 ) == 0 && jkx::ProtectDamage( 7, 1 ) == 6 );
	static_assert( jkx::ProtectDamage( 7, 2 ) == 4 && jkx::ProtectDamage( 7, 3 ) == 2 );
	static_assert( jkx::AbsorbGain( 1, 3 ) == 1 && jkx::AbsorbGain( 15, 2 ) == 10 && jkx::AbsorbGain( 0, 1 ) == 0 );
	static_assert( jkx::RageAttackPower( 0, 3, false ) == 0 && jkx::RageAttackPower( 2, 3, false ) == 5 );
	static_assert( jkx::RageAttackPower( 3, 0, true ) == 1 );
	static_assert( jkx::RageDamage( 0.1f, 3, false ) == 0.1f && jkx::RageDamage( 5, 3, false ) == 20 );
	static_assert( jkx::RageDamage( 5, 0, true ) == 2.5f && jkx::RageDamage( 5, 0, false ) == 5 );
	static_assert( jkx::RageFireTime( 401, 2, false ) == 300 && jkx::RageFireTime( 401, 0, true ) == 601 );
	static_assert( jkx::RageInterval( 1 ) == 100 && jkx::RageInterval( 2 ) == 250 && jkx::RageInterval( 3 ) == 500 );
	static_assert( jkx::RageRecovery( 2000, 7000 ) == 7000 && jkx::RageRecovery( 3000, 2900 ) == 13000 );
	static_assert( jkx::HealAmountJK3( 0 ) == 3 && jkx::HealAmountJK3( 1 ) == 2 && jkx::HealAmountJK3( 2 ) == 1 );
	static_assert( !jkx::SightVisible( 1, false, false, 32, 1 ) && jkx::SightVisible( 1, false, true, 6000, -1 ) );
	static_assert( jkx::SightVisible( 1, true, false, 127, -1 ) && !jkx::SightVisible( 1, true, false, 1025, 1 ) );
	static_assert( jkx::SightVisible( 2, false, false, 2000, 1 ) && !jkx::SightVisible( 3, true, false, 4000, 0.5f ) );
	static_assert( jkx::ForceGestureJK3( jkx::campaignPower_t::Protect, 1, false ) );
	static_assert( !jkx::ForceGestureJK3( jkx::campaignPower_t::Protect, 1, true ) );
	static_assert( !jkx::ForceGestureJK3( jkx::campaignPower_t::Absorb, 2, true ) );
	static_assert( !jkx::ForceGestureJK3( jkx::campaignPower_t::Rage, 1, true ) );
	static_assert( !jkx::ForceGestureJK3( jkx::campaignPower_t::Sight, 1, false ) );
	static_assert( jkx::LightningInFOV( 20, -35 ) );
	static_assert( !jkx::LightningInFOV( -21, 0 ) );
	static_assert( !jkx::LightningInFOV( 0, 36 ) );
	static_assert( jkx::BreakForceBound( 3, 2, false, true ) == 37 );
	static_assert( jkx::BreakForceBound( 3, 2, true, true ) == 47 );
	static_assert( jkx::BreakForceBound( 3, 2, true, false ) == 47 );
	static_assert( jkx::BreakForceBound( 10, 2, true, false ) == 1 );
	static_assert( jkx::DrainAmount( 3, true, 0 ) == 7 && jkx::DrainAmount( 2, false, 1 ) == 1 );
	static_assert( jkx::DrainAmount( 1, true, 2 ) == 0 && jkx::DrainAmount( 3, false, 0 ) == 4 );
	static_assert( StaffDamage( true, 0, 0 ) == 12 && StaffDamage( true, 2, 8 ) == 20 );
	static_assert( StaffDamage( false, 0, 0 ) == 5 && StaffDamage( false, 2, 5 ) == 30 );
	static_assert( NpcAttackJK3( weapon_t::WP_JAWA, true ) == npcAttack_t::Primary );
	static_assert( NpcAttackJK3( weapon_t::WP_BLASTER_PISTOL, true ) == npcAttack_t::Secondary );
	static_assert( NpcAttackJK3( weapon_t::WP_SCEPTER, true ) == npcAttack_t::Primary );
	static_assert( NpcAttackJK3( weapon_t::WP_TUSKEN_RIFLE, false ) == npcAttack_t::Melee );
	static_assert( NpcAttackJK3( weapon_t::WP_TUSKEN_RIFLE, true ) == npcAttack_t::Secondary );
	static_assert( NpcAttackJK3( weapon_t::WP_TUSKEN_STAFF, false ) == npcAttack_t::Animation );
	static_assert( NpcAttackJK3( weapon_t::WP_NOGHRI_STICK, false ) == npcAttack_t::Primary );
	static_assert( NpcAttackJK3( weapon_t::WP_NOGHRI_STICK, true ) == npcAttack_t::Animation );
	const char *const expected[] = { "weapon_saber",	 "weapon_bryar",	"weapon_e11",	   "weapon_disruptor",
									 "weapon_bowcaster", "weapon_repeater", "weapon_demp2",	   "weapon_flechette",
									 "weapon_rocket",	 "weapon_thermal",	"weapon_tripmine", "weapon_detpack",
									 "weapon_baton" };
	for ( int number = 1; number <= int( sizeof( expected ) / sizeof( expected[ 0 ] ) ); ++number ) {
		const char *name = jkx::GiveWeaponName( number );
		if ( name == nullptr || std::strcmp( name, expected[ number - 1 ] ) != 0 ) {
			std::fprintf( stderr, "JK2 give weaponnum %d did not select %s\n", number, expected[ number - 1 ] );
			return false;
		}
	}
	const int forwardOrder[] = { 1, 2, 3, 4, 5, 6, 7, 8, 13, 9, 10, 11, 12, 1 };
	for ( int i = 1; i < 14; ++i ) {
		if ( jkx::CycleWeaponJK3( forwardOrder[ i - 1 ], true ) != forwardOrder[ i ] ||
			 ( i < 13 && jkx::CycleWeaponJK3( forwardOrder[ i ], false ) != forwardOrder[ i - 1 ] ) ) {
			return false;
		}
	}
	for ( int number = 9; number >= 1; --number ) {
		const weapon_t oldWeapon = static_cast<weapon_t>( number );
		if ( WeaponFromRetail( number, false ) != oldWeapon ||
			 WeaponFromRetail( number, true ) != ( number == 2 ? weapon_t::WP_BLASTER_PISTOL : oldWeapon ) ) {
			return false;
		}
	}
	if ( jkx::CycleWeaponJK3( 1, false ) != 17 || jkx::CycleWeaponJK3( 14, false ) != 12 ) {
		return false;
	}
	const int academyNumbers[] = { 18, 3, 1, 4, 5, 6, 7, 8, 9, 10, 11, 12, 17, 2, 13, 14 };
	for ( int slot = 0; slot < 16; ++slot ) {
		const jkx::weapon_t weapon = jkx::CampaignWeapon( slot, true );
		if ( weapon != jkx::WeaponFromRetail( academyNumbers[ slot ], true ) || !jkx::GiveWeaponName( int( weapon ) ) ||
			 jkx::CampaignWeapon( slot, false ) != ( slot < 13 ? weapon : jkx::weapon_t::WP_NONE ) ) {
			return false;
		}
	}
	for ( int number = 24; number <= 28; ++number ) {
		const jkx::weapon_t weapon = jkx::WeaponFromRetail( number, true );
		if ( weapon == jkx::weapon_t::WP_NONE || jkx::GiveWeaponName( int( weapon ) ) ) {
			return false;
		}
	}
	if ( jkx::WeaponFromRetail( 2, false ) != jkx::weapon_t::WP_BRYAR_PISTOL ||
		 jkx::WeaponFromRetail( 2, true ) != jkx::weapon_t::WP_BLASTER_PISTOL ||
		 jkx::WeaponFromRetail( 13, false ) != jkx::weapon_t::WP_STUN_BATON ||
		 jkx::WeaponFromRetail( 13, true ) != jkx::weapon_t::WP_CONCUSSION ||
		 jkx::WeaponFromRetail( 17, true ) != jkx::weapon_t::WP_STUN_BATON ||
		 jkx::WeaponFromRetail( 18, true ) != jkx::weapon_t::WP_BRYAR_PISTOL ||
		 jkx::WeaponFromRetail( 18, false ) != jkx::weapon_t::WP_NONE ) {
		return false;
	}
	if ( jkx::GiveWeaponName( -1 ) != nullptr || jkx::GiveWeaponName( 0 ) != nullptr ||
		 jkx::GiveWeaponName( 17 ) != nullptr ) {
		std::fprintf( stderr, "JK2 give accepted an unsupported weapon number\n" );
		return false;
	}
	return true;
}

static bool CheckPainChance( ) {
	using jk2::painSource_t;
	// Half health lost and one eighth of maximum health in the hit give 0.5 before skill scaling.
	for ( int skill = 0; skill < 3; ++skill ) {
		const float expected[] = { 0.5f, 0.25f, 0.05f };
		if ( jk2::NPCPainChance( painSource_t::ORDINARY, false, false, false, false, 0, skill, 80, 160, 20 ) !=
			 expected[ skill ] ) {
			return false;
		}
	}
	return jk2::NPCPainChance( painSource_t::ORDINARY, false, false, false, true, 0, 2, 150, 160, 1 ) == 1.0f &&
		   jk2::NPCPainChance( painSource_t::ORDINARY, false, false, false, false, 0, 2, 79, 160, 81 ) == 1.0f &&
		   jk2::NPCPainChance( painSource_t::ORDINARY, false, false, false, false, 0, 2, 80, 160, 80 ) == 0.125f &&
		   jk2::NPCPainChance( painSource_t::MELEE, false, false, false, false, 0, 0, 80, 160, 4 ) == 0.0f &&
		   jk2::NPCPainChance( painSource_t::MELEE, false, false, false, false, jk2::RANK_CAPTAIN, 2, 80, 160, 4 ) ==
			   1.0f &&
		   jk2::NPCPainChance( painSource_t::MELEE, true, false, true, false, 0, 2, 80, 160, 0 ) == 0.5f &&
		   jk2::NPCPainChance( painSource_t::ELECTROCUTION, false, false, false, false, 0, 2, 159, 160, 1 ) == 1.0f &&
		   jk2::NPCPainChance( painSource_t::CRUSH, false, false, true, false, 0, 2, 159, 160, 1 ) == 0.5f &&
		   jk2::NPCPainChance( painSource_t::ORDINARY, false, true, true, false, 0, 2, 159, 160, 1 ) == 1.1f;
}

static bool CheckParryDelays( ) {
	if ( jk2::CheckForStrongAttackMomentum( jkx::LS_S_T2B, 3, true, 1000, 250 ) ||
		 !jk2::CheckForStrongAttackMomentum( jkx::LS_S_T2B, 3, true, 1000, 249 ) ||
		 jk2::CheckForStrongAttackMomentum( jkx::LS_R_T2B, 4, true, 1000, 750 ) ||
		 !jk2::CheckForStrongAttackMomentum( jkx::LS_R_T2B, 4, true, 1000, 751 ) ||
		 !jk2::CheckForStrongAttackMomentum( jkx::LS_A_T2B, 3, true, 400, 10 ) ||
		 jk2::CheckForStrongAttackMomentum( jkx::LS_A_T2B, 5, true, 400, 10 ) ||
		 jk2::CheckForStrongAttackMomentum( jkx::LS_A_T2B, 3, false, 400, 10 ) ) {
		return false;
	}
	for ( int skill = 0; skill <= 2; ++skill ) {
		if ( jk2::JediPainDefenseDelay( true, jk2::RANK_CIVILIAN, skill ) != ( 3 - skill ) * 50 ||
			 jk2::JediPainDefenseDelay( false, jk2::RANK_LT_JG, skill ) != ( 3 - skill ) * 100 ||
			 jk2::JediPainDefenseDelay( false, jk2::RANK_LT_JG - 1, skill ) != ( 3 - skill ) * 200 ) {
			return false;
		}
	}
	IdleDraws rolls = { { 103, 0, 2 }, { 151, 3, 3 }, 0, true };
	using jk2::jediDefense_t;
	IdleDraws	alora  = { { 0, 0, 0 }, { 3, 3, 3 }, 0, true };
	IdleDraws	tavion = { { 0, 1, 0 }, { 3, 2, 0 }, 0, true };
	const char *spin   = jkx::JediButterflyJK3( alora, true, true, 225, false );
	const char *left   = jkx::JediButterflyJK3( tavion, true, false, 225, false );
	if ( !spin || strcmp( spin, "BOTH_ALORA_SPIN" ) || !left || strcmp( left, "BOTH_BUTTERFLY_LEFT" ) ||
		 jkx::JediButterflyJK3( alora, true, true, 0, false ) ||
		 jkx::JediButterflyJK3( alora, true, true, 225, true ) || alora.count != 3 || tavion.count != 2 ||
		 !alora.valid || !tavion.valid ) {
		return false;
	}
	IdleDraws backOff = { { 4, 5 }, { jk2::RANK_LT + 4, jk2::RANK_LT + 4 }, 0, true };
	if ( jkx::JediStartBackOffJK3( backOff, jk2::RANK_LT ) || !jkx::JediStartBackOffJK3( backOff, jk2::RANK_LT ) ||
		 !backOff.valid || jkx::JediLockPressChanceJK3( 6, true, true, false ) != 20 ||
		 jkx::JediLockPressChanceJK3( 6, false, true, false ) != 10 ||
		 jkx::JediLockPressChanceJK3( 6, false, false, true ) != 5 ||
		 jkx::JediLockPressChanceJK3( 6, false, false, false ) != 6 ) {
		return false;
	}
	IdleDraws academy = { { 2, 0, 1 }, { 3, 3, 2 }, 0, true };
	if ( jkx::JediReCalcParryTimeJK3( academy, 2, jk2::RANK_LT, true, jediDefense_t::PARRY, 0, false ) != 50 ||
		 jkx::JediReCalcParryTimeJK3( academy, 1, jk2::RANK_LT, true, jediDefense_t::DUCK_PARRY, 0, false ) != 350 ||
		 jkx::JediReCalcParryTimeJK3( academy, 0, jk2::RANK_LT, true, jediDefense_t::JUMP, 0, false ) != 600 ||
		 jkx::JediReCalcParryTimeJK3( academy, 2, jk2::RANK_LT, false, jediDefense_t::DODGE, 432, true ) != 432 ||
		 jkx::JediReCalcParryTimeJK3( academy, 2, jk2::RANK_LT, false, jediDefense_t::OTHER, 0, true ) != 150 ||
		 jkx::JediReCalcParryTimeJK3( academy, 0, jk2::RANK_LT, false, jediDefense_t::FORCE_JUMP, 0, false ) != 500 ||
		 jkx::JediReCalcParryTimeJK3( academy, 1, jk2::RANK_CREWMAN, false, jediDefense_t::PARRY, 0, false ) != 400 ||
		 !academy.valid || academy.count != 3 ) {
		return false;
	}
	IdleDraws disarmed = { { 0, 1, 2 }, { 3, 3, 3 }, 0, true };
	if ( jk2::JediReCalcParryTime( disarmed, 1, jk2::RANK_LT, true, jediDefense_t::PARRY, 0, true ) != 0 ||
		 jk2::JediReCalcParryTime( disarmed, 1, jk2::RANK_LT, false, jediDefense_t::DODGE, 465, true ) != 465 ||
		 jk2::JediReCalcParryTime( disarmed, 0, jk2::RANK_LT, true, jediDefense_t::DUCK, 0, true ) != 50 ||
		 jk2::JediReCalcParryTime( disarmed, 1, jk2::RANK_CREWMAN, false, jediDefense_t::JUMP, 0, true ) != 100 ||
		 jk2::JediReCalcParryTime( disarmed, 1, jk2::RANK_CIVILIAN, false, jediDefense_t::PARRY, 0, true ) != 150 ||
		 !disarmed.valid || disarmed.count != 3 ) {
		return false;
	}
	if ( jk2::JediReCalcParryTime( rolls, 1, jk2::RANK_LT, false, jediDefense_t::CARTWHEEL, 825 ) != 825 ||
		 jk2::JediReCalcParryTime( rolls, 1, jk2::RANK_CREWMAN, false, jediDefense_t::FORCE_JUMP ) != 200 ||
		 jk2::JediReCalcParryTime( rolls, 1, jk2::RANK_CREWMAN, false, jediDefense_t::JUMP ) != 150 ||
		 rolls.count != 0 ) {
		return false;
	}
	return jk2::JediReCalcParryTime( rolls, 0, jk2::RANK_LT, true ) == 100 &&
		   jk2::JediReCalcParryTime( rolls, 1, jk2::RANK_LT, true ) == 0 &&
		   jk2::JediReCalcParryTime( rolls, 2, jk2::RANK_LT, true ) == 0 && rolls.count == 0 &&
		   jk2::JediReCalcParryTime( rolls, 2, jk2::RANK_LT, false ) == 103 &&
		   jk2::JediReCalcParryTime( rolls, 1, jk2::RANK_LT, false ) == 50 &&
		   jk2::JediReCalcParryTime( rolls, 1, jk2::RANK_CIVILIAN, false ) == 300 && rolls.count == 3 && rolls.valid;
}

static bool CheckChannelStart( ) {
	return !jk2::JediCanStartChannel( true, false, 25, 1000, 0 ) &&
		   jk2::JediCanStartChannel( true, false, 26, 1000, 1100 ) &&
		   !jk2::JediCanStartChannel( false, true, 24, 1000, 0 ) &&
		   !jk2::JediCanStartChannel( false, true, 25, 999, 1000 ) &&
		   jk2::JediCanStartChannel( false, true, 25, 1000, 1000 );
}

static bool CheckJumpGuard( ) {
	IdleDraws				   left	  = { { 0, 0, 0 }, { 3001, 3, 2 }, 0, true };
	IdleDraws				   right  = { { 3000, 2, 1 }, { 3001, 3, 2 }, 0, true };
	const jk2::jediJumpGuard_t first  = jk2::JediJumpGuard( left );
	const jk2::jediJumpGuard_t second = jk2::JediJumpGuard( right );
	return left.valid && right.valid && left.count == 3 && right.count == 3 && first.chaseDelay == 2000 &&
		   first.forward == -127 && !first.lowerRight && second.chaseDelay == 5000 && second.forward == 127 &&
		   second.lowerRight;
}

static bool CheckWalkButton( ) {
	return jk2::JediWalkButton( 0, 99, 100, 0 ) && jk2::JediWalkButton( 0, 100, 100, 0 ) &&
		   !jk2::JediWalkButton( 0, 101, 100, 0 ) && !jk2::JediWalkButton( 127, 99, 100, 0 ) &&
		   !jk2::JediWalkButton( -127, 99, 100, 0 ) && jk2::JediWalkButton( 127, 99, 0, 100 ) &&
		   jk2::JediWalkButton( 127, 100, 0, 100 ) && !jk2::JediWalkButton( 127, 101, 0, 100 );
}

static bool CheckGripTicks( ) {
	IdleDraws escape = { { 90, 1, 0 }, { 91, 61, 31 }, 0, true };
	if ( jk2::JediBreakGrip( escape, 1, 0 ) || jk2::JediBreakGrip( escape, 3, 1 ) ||
		 !jk2::JediBreakGrip( escape, 5, 2 ) || !escape.valid ) {
		return false;
	}
	IdleDraws npc	 = { { 0, 750, 600 }, { 751, 751, 601 }, 0, true };
	IdleDraws player = { { 0, 500, 250 }, { 501, 501, 501 }, 0, true };
	return jk2::GripFirstDelay( 1 ) == 250 && jk2::GripFirstDelay( 2 ) == 1000 && jk2::GripFirstDelay( 3 ) == 1000 &&
		   jk2::GripDamage( 1 ) == 0 && jk2::GripDamage( 2 ) == 6 && jk2::GripDamage( 3 ) == 9 &&
		   jk2::GripCarrySpeed( 3.0f ) == 25.0f && jk2::GripCarrySpeed( 60.0f ) == 400.0f &&
		   jk2::GripTickDelay( npc, 1, false ) == 250 && jk2::GripTickDelay( npc, 2, false ) == 1000 &&
		   jk2::GripTickDelay( npc, 3, false ) == 750 && jk2::GripTickDelay( player, 1, true ) == 100 &&
		   jk2::GripTickDelay( player, 2, true ) == 600 && jk2::GripTickDelay( player, 3, true ) == 350 && npc.valid &&
		   player.valid;
}

static bool CheckJumpClips( ) {
	return !std::strcmp( jk2::JediLandingClip( -1, 0, true, jk2::RANK_LT, false ), "BOTH_LAND1" ) &&
		   !std::strcmp( jk2::JediLandingClip( -1, 0, true, jk2::RANK_LT, true ), "BOTH_LANDBACK1" ) &&
		   !std::strcmp( jk2::JediLandingClip( 0, -1, true, jk2::RANK_LT_JG, false ), "BOTH_FORCELANDLEFT1" ) &&
		   !std::strcmp( jk2::JediLandingClip( 0, 1, false, jk2::RANK_LT, false ), "BOTH_LANDRIGHT1" ) &&
		   !std::strcmp( jk2::JediTakeoffClip( 0, 0, true, jk2::RANK_COMMANDER ), "BOTH_JUMP1" ) &&
		   !std::strcmp( jk2::JediTakeoffClip( 1, -1, true, jk2::RANK_CREWMAN ), "BOTH_FLIP_F" ) &&
		   !std::strcmp( jk2::JediTakeoffClip( -1, 1, true, jk2::RANK_LT_JG ), "BOTH_FORCEJUMPBACK1" ) &&
		   !std::strcmp( jk2::JediTakeoffClip( 0, -1, true, jk2::RANK_LT ), "BOTH_FLIP_L" ) &&
		   !std::strcmp( jk2::JediTakeoffClip( 0, 1, false, jk2::RANK_LT ), "BOTH_JUMPRIGHT1" );
}

struct LandingDraws {
	int	 draws;
	bool valid;

	int operator( )( int bound ) {
		valid = valid && bound == 2;
		return draws++ % 2;
	}
};

static bool CheckChaseLanding( ) {
	IdleDraws knock = { { jk2::RANK_CAPTAIN, jk2::RANK_CAPTAIN + 1, 0 },
						{ jk2::RANK_CAPTAIN + 2, jk2::RANK_CAPTAIN + 2, jk2::RANK_CAPTAIN + 2 },
						0,
						true };
	if ( jk2::JediLandingKnockdown( knock, true, false, false, true, 0, true ) ||
		 jk2::JediLandingKnockdown( knock, true, true, false, true, jk2::RANK_CAPTAIN, true ) ||
		 !jk2::JediLandingKnockdown( knock, true, true, false, true, jk2::RANK_CAPTAIN, true ) ||
		 !jk2::JediLandingKnockdown( knock, false, false, true, true, jk2::RANK_CAPTAIN, false ) || !knock.valid ||
		 knock.count != 3 ) {
		return false;
	}
	for ( int choice = 0; choice < 4; ++choice ) {
		int		  forward = 0;
		int		  right	  = 0;
		IdleDraws draws	  = { { choice != 0, choice != 1, choice == 3 }, { 4, 4, 2 }, 0, true };
		jk2::JediJumpOffDirection( draws, forward, right );
		const int count = draws.count;
		jk2::JediJumpOffDirection( draws, forward, right );
		if ( !draws.valid || count != draws.count || count != ( choice < 2 ? choice + 1 : 3 ) ||
			 forward != ( choice == 0	? 127
						  : choice == 1 ? -127
										: 0 ) ||
			 right != ( choice == 2	  ? 127
						: choice == 3 ? -127
									  : 0 ) ) {
			return false;
		}
	}

	if ( !jk2::JediUpdateLastSeenLocation( false, true, true, true ) ||
		 jk2::JediUpdateLastSeenLocation( false, true, false, true ) ||
		 jk2::JediUpdateLastSeenLocation( false, true, true, false ) ||
		 !jk2::JediUpdateLastSeenLocation( false, false, false, false ) ||
		 jk2::JediUpdateLastSeenLocation( true, true, true, true ) ) {
		return false;
	}
	if ( !jk2::JediRecentOpponent( 900, 401, true ) || jk2::JediRecentOpponent( 900, 400, true ) ||
		 jk2::JediRecentOpponent( 900, 899, false ) ) {
		return false;
	}

	using Hunt = jk2::jediHunt_t;
	if ( jk2::JediRetryFollowJump( true, true, 64 ) || jk2::JediRetryFollowJump( true, true, -64 ) ||
		 !jk2::JediRetryFollowJump( true, true, 65 ) || !jk2::JediRetryFollowJump( true, true, -65 ) ||
		 jk2::JediRetryFollowJump( false, true, 80 ) || jk2::JediRetryFollowJump( true, false, 80 ) ) {
		return false;
	}
	if ( jk2::JediHuntResult( false, true, false, true ) != Hunt::HOLD_POSITION ||
		 jk2::JediHuntResult( false, true, true, true ) != Hunt::TRY_BLOCKED_DEST ||
		 jk2::JediHuntResult( false, false, true ) != Hunt::TRY_BLOCKED_DEST ||
		 jk2::JediHuntResult( false, false, false ) != Hunt::RESUME_COMBAT ||
		 jk2::JediHuntResult( true, true, true ) != Hunt::RESUME_COMBAT ||
		 jk2::JediHuntResult( true, true, false ) != Hunt::RESUME_COMBAT ||
		 jk2::JediHuntResult( true, false, true ) != Hunt::TRY_BLOCKED_DEST ||
		 jk2::JediHuntResult( true, false, false ) != Hunt::FOLLOW_ROUTE ) {
		return false;
	}

	if ( jk2::JediFacingCommand( 90, -45, 9 ) != 9830 * ( 360.0f / 65536.0f ) ||
		 jk2::JediFacingCommand( 90, 4, 9 ) != 90.0f || !jk2::JediFacingEnemy( 0, 359, 90, 92 ) ||
		 jk2::JediFacingEnemy( 359, 0, 90, 90 ) || jk2::JediFacingEnemy( 90, 90, 359, 0 ) ) {
		return false;
	}

	LandingDraws random	 = { 0, true };
	int			 calls	 = 0;
	bool		 matched = true;
	const bool	 found	 = jk2::JediChaseLanding( random, true, -12, 14, -16, 20, [ & ]( float x, float y ) {
		++calls;
		matched = matched && x == -15.0f * calls && y == 25.0f * calls;
		return calls == 3;
	} );
	if ( !found || !matched || !random.valid || random.draws != 6 || calls != 3 ) {
		return false;
	}
	calls			  = 0;
	const bool unsafe = jk2::JediChaseLanding( random, true, -12, 14, -16, 20, [ & ]( float x, float y ) {
		++calls;
		matched = matched && ( calls == 11 ? x == 0 && y == 0 : x == -15.0f * calls && y == 25.0f * calls );
		return false;
	} );
	const bool direct = jk2::JediChaseLanding( random, false, -12, 14, -16, 20, []( float x, float y ) {
		return x == 0 && y == 0;
	} );
	return matched && !unsafe && direct && calls == 11 && random.valid && random.draws == 26;
}

static bool CheckJumpFloor( ) {
	using Step = jk2::jediChaseStep_t;
	if ( jk2::JediChaseStep( 29, 100, -1 ) != Step::ADVANCE || jk2::JediChaseStep( 30, 100, -1 ) != Step::JUMP ||
		 jk2::JediChaseStep( 149, 210, -129 ) != Step::ADVANCE ||
		 jk2::JediChaseStep( 150, 210, -129 ) != Step::FORCE_JUMP ||
		 jk2::JediChaseStep( 149, 210, -128 ) != Step::FORCE_JUMP ||
		 jk2::JediChaseStep( 20, 210, -400 ) != Step::NONE || jk2::JediChaseStep( 29, 550, -1 ) != Step::NONE ||
		 jk2::JediChaseStep( 150, 0, 80 ) != Step::FORCE_JUMP || jk2::JediChaseStep( 150, 199, 31 ) != Step::JUMP ||
		 jk2::JediChaseStep( 150, 199, 32 ) != Step::FORCE_JUMP ) {
		return false;
	}
	float bottom;
	return jkx::JediJumpFloorProbe( 100, 125, bottom ) && bottom == -28 &&
		   jkx::JediJumpFloorProbe( 100, -300, bottom ) && bottom == -428 &&
		   !jkx::JediJumpFloorProbe( 100, -301, bottom ) && CheckChaseLanding( );
}

static bool CheckWallFlip( ) {
	using jk2::jediWallMove_t;
	return jk2::JediWallJumpEligible( jk2::RANK_CREWMAN, 1, 401, 401 ) &&
		   jk2::JediWallJumpEligible( jk2::RANK_LT, 1, 401, 401 ) &&
		   !jk2::JediWallJumpEligible( jk2::RANK_LT_JG, 3, 401, 401 ) &&
		   !jk2::JediWallJumpEligible( jk2::RANK_LT, 0, 401, 401 ) &&
		   !jk2::JediWallJumpEligible( jk2::RANK_LT, 1, 400, 401 ) &&
		   !jk2::JediWallJumpEligible( jk2::RANK_LT, 1, 401, 400 ) && jk2::JediCanUseWall( false, false, 1, 199 ) &&
		   !jk2::JediCanUseWall( true, true, 1, 0 ) && !jk2::JediCanUseWall( false, false, 0.7f, 0 ) &&
		   jk2::JediCanUseWall( false, true, 0, 0 ) && !jk2::JediCanUseWall( false, true, 1, 200 ) &&
		   jk2::JediWallMove( 128, 0.25f, 1, -1 ) == jediWallMove_t::FLIP &&
		   jk2::JediWallMove( -128, 0.75f, 1, 0 ) == jediWallMove_t::FLIP &&
		   jk2::JediWallMove( -128, 0.75f, 0.5f, -1 ) == jediWallMove_t::NONE &&
		   jk2::JediWallMove( -128, 0.75f, 0.5f, 0 ) == jediWallMove_t::RUN_LEFT &&
		   jk2::JediWallMove( 128, 0.25f, 0.5f, 1 ) == jediWallMove_t::RUN_LEFT &&
		   jk2::JediWallMove( 128, 0.5f, 1, 1 ) == jediWallMove_t::RUN_LEFT;
}

static bool CheckLateralFlips( ) {
	IdleDraws aerial	= { { 1, 1 }, { 2, 2 }, 0, true };
	IdleDraws cartwheel = { { 1, 0 }, { 2, 2 }, 0, true };
	IdleDraws occupied	= { { 1 }, { 2 }, 0, true };
	if ( jk2::JediLateralFlip( aerial, true, jk2::RANK_CAPTAIN, false, true ) ||
		 jk2::JediLateralFlip( aerial, false, jk2::RANK_LT_JG, false, true ) ||
		 jk2::JediLateralFlip( occupied, false, jk2::RANK_LT, true, false ) ) {
		return false;
	}
	const char *left  = jk2::JediLateralFlip( aerial, false, jk2::RANK_LT, false, true );
	const char *right = jk2::JediLateralFlip( cartwheel, false, jk2::RANK_CREWMAN, false, false );
	return left && right && std::strcmp( left, "BOTH_ARIAL_LEFT" ) == 0 &&
		   std::strcmp( right, "BOTH_CARTWHEEL_RIGHT" ) == 0 && aerial.valid && cartwheel.valid && occupied.valid &&
		   occupied.count == 1;
}

static bool CheckButterfly( ) {
	IdleDraws draws = { { 0, 0, 1 }, { 3, 3, 2 }, 0, true };
	if ( jk2::JediButterfly( draws, false, 225, false ) || jk2::JediButterfly( draws, true, 320, false ) ||
		 draws.count != 0 || jk2::JediButterfly( draws, true, 225, true ) || draws.count != 1 ) {
		return false;
	}
	const char *clip = jk2::JediButterfly( draws, true, 225, false );
	return clip && std::strcmp( clip, "BOTH_BUTTERFLY_LEFT" ) == 0 && draws.count == 3 && draws.valid;
}

static bool CheckStrongJump( ) {
	IdleDraws draws = { { 1, 0, 0 }, { 2, 2, 2 }, 0, true };
	if ( !jk2::JediStrongJump( draws, 3, false, true, true, true, true, 2, false, jk2::RANK_LT ) ||
		 jk2::JediStrongJump( draws, 3, true, true, true, false, true, 2, false, jk2::RANK_LT ) ||
		 jk2::JediStrongJump( draws, 2, true, true, true, true, true, 2, false, jk2::RANK_LT ) ||
		 jk2::JediStrongJump( draws, 3, false, false, true, true, false, 2, false, jk2::RANK_LT ) ||
		 jk2::JediStrongJump( draws, 3, false, false, false, true, true, 2, false, jk2::RANK_LT ) ||
		 jk2::JediStrongJump( draws, 3, false, false, true, true, true, 1, false, jk2::RANK_LT ) ||
		 jk2::JediStrongJump( draws, 3, false, false, true, true, true, 2, true, jk2::RANK_LT ) ||
		 jk2::JediStrongJump( draws, 3, false, false, true, true, true, 2, false, jk2::RANK_LT_JG ) ||
		 draws.count != 0 ) {
		return false;
	}
	return !jk2::JediStrongJump( draws, 4, true, true, true, true, true, 2, false, jk2::RANK_LT ) &&
		   jk2::JediStrongJump( draws, 4, true, true, true, true, true, 2, false, jk2::RANK_LT ) &&
		   jk2::JediStrongJump( draws, 2, true, false, true, false, true, 2, false, jk2::RANK_CREWMAN ) &&
		   draws.count == 3 && draws.valid;
}

static bool CheckFlipTargets( ) {
	float yaw = 0.0f;
	if ( jk2::JediFlipYaw( 30, 299, yaw ) || !jk2::JediFlipYaw( 30, 300, yaw ) || yaw != 30 ||
		 !jk2::JediFlipYaw( 30, 850, yaw ) || yaw != 120 || !jk2::JediFlipYaw( 30, 1400, yaw ) || yaw != 210 ||
		 jk2::JediFlipYaw( 30, 1401, yaw ) ) {
		return false;
	}
	IdleDraws grounded = { { 2, 0, 0 }, { 3, 3, 3 }, 0, true };
	IdleDraws airborne = { { 2, 0 }, { 3, 3 }, 0, true };
	if ( jk2::JediTryFlipAttack( grounded, 3, 3, false, true, false, jk2::RANK_LT ) ||
		 jk2::JediTryFlipAttack( grounded, 5, 3, false, false, true, jk2::RANK_LT ) ||
		 jk2::JediTryFlipAttack( grounded, 5, 3, true, true, false, jk2::RANK_LT ) || grounded.count != 0 ||
		 jk2::JediTryFlipAttack( grounded, 5, 3, false, true, false, jk2::RANK_LT ) || grounded.count != 1 ||
		 !jk2::JediTryFlipAttack( grounded, 5, 3, false, true, false, jk2::RANK_LT ) || grounded.count != 3 ||
		 !jk2::JediTryFlipAttack( airborne, 2, 2, false, true, true, jk2::RANK_CREWMAN ) || airborne.count != 2 ||
		 !grounded.valid || !airborne.valid ) {
		return false;
	}
	return jk2::JediFlipTarget( 5, jk2::RANK_LT, 2, 99, 0.31f ) &&
		   jk2::JediFlipTarget( 2, jk2::RANK_CREWMAN, 3, 45, 1 ) &&
		   !jk2::JediFlipTarget( 2, jk2::RANK_LT_JG, 3, 45, 1 ) && !jk2::JediFlipTarget( 3, jk2::RANK_LT, 3, 45, 1 ) &&
		   !jk2::JediFlipTarget( 2, jk2::RANK_LT, 1, 45, 1 ) && !jk2::JediFlipTarget( 2, jk2::RANK_LT, 3, 100, 1 ) &&
		   !jk2::JediFlipTarget( 2, jk2::RANK_LT, 3, 45, 0.3f );
}

static bool CheckGroundedSaberRequest( ) {
	return !jk2::JediRequestsGroundedSaber( false, false, false, true ) &&
		   jk2::JediRequestsGroundedSaber( false, true, false, false ) &&
		   !jk2::JediRequestsGroundedSaber( false, true, true, true ) &&
		   !jk2::JediRequestsGroundedSaber( true, false, true, false ) &&
		   jk2::JediRequestsGroundedSaber( true, false, true, true ) &&
		   jk2::JediRequestsGroundedSaber( true, true, true, true );
}

static bool CheckLateralCommands( ) {
	IdleDraws draws	 = { { 1250, 0, 0 }, { 1251, 1001, 1251 }, 0, true };
	int		  left	 = 0;
	int		  right	 = 0;
	int		  center = 0;
	return jk2::JediLateralCommand( draws, 100, -127, left, right, center ) == -127 && left == 1600 &&
		   jk2::JediLateralCommand( draws, 110, 0, left, right, center ) == -127 &&
		   jk2::JediLateralCommand( draws, 120, 127, left, right, center ) == 0 && !left && center == 1120 &&
		   jk2::JediLateralCommand( draws, 1120, 127, left, right, center ) == 0 &&
		   jk2::JediLateralCommand( draws, 1121, 127, left, right, center ) == 127 && right == 1371 &&
		   jk2::JediLateralCommand( draws, 1371, 0, left, right, center ) == 127 &&
		   jk2::JediLateralCommand( draws, 1372, 0, left, right, center ) == 0 && draws.valid && draws.count == 3;
}

static bool CheckRangedForce( ) {
	// Outcast irand from seed zero. An accepted hand-power roll and a failed
	// Pull roll must still allow the following Lightning coin flip to succeed.
	unsigned int seed		= 0;
	const int	 bounds[]	= { 2, 3, 2, 2, 3, 2, 2, 3, 2 };
	const int	 expected[] = { 0, 0, 1, 0, 1, 0, 0, 1, 1 };
	for ( int i = 0; i < 9; ++i ) {
		if ( RavenRandomInteger( seed, bounds[ i ] ) != expected[ i ] ) {
			return false;
		}
	}
	if ( jk2::JediInPowerRange( 50, false ) || !jk2::JediInPowerRange( 51, false ) ||
		 jk2::JediInPowerRange( 64, true ) || !jk2::JediInPowerRange( 65, true ) ||
		 !jk2::JediInPowerRange( 256, false ) || jk2::JediInPowerRange( 257, false ) ) {
		return false;
	}
	IdleDraws declined = { { 0, 100, 5 }, { 101, 101, 51 }, 0, true };
	if ( jk2::JediRangedOpportunity( declined, 100, 5, false, true ) ||
		 jk2::JediRangedOpportunity( declined, 201, 5, false, true ) || declined.count != 3 || !declined.valid ) {
		return false;
	}
	IdleDraws opportunity = { { 100, 5, 0 }, { 101, 51, 6 }, 0, true };
	if ( jk2::JediRangedOpportunity( opportunity, 257, 5, false, false ) ||
		 jk2::JediRangedOpportunity( opportunity, 64, 5, true, false ) ||
		 !jk2::JediRangedOpportunity( opportunity, 65, 5, true, false ) || !opportunity.valid ||
		 opportunity.count != 3 ) {
		return false;
	}
	IdleDraws thrower = { { 0, 1, 6 }, { 11, 7, 8 }, 0, true };
	if ( jk2::JediGripThrower( thrower, true, true, false, 2, jk2::RANK_CAPTAIN ) ||
		 jk2::JediGripThrower( thrower, true, false, true, 2, jk2::RANK_CAPTAIN ) ||
		 !jk2::JediGripThrower( thrower, true, true, true, 2, jk2::RANK_CAPTAIN ) || !thrower.valid ||
		 thrower.count != 3 ) {
		return false;
	}
	IdleDraws hand = { { 0, 1, 0 }, { 2, 2, 2 }, 0, true };
	return !jk2::JediChooseHandPower( hand, jk2::RANK_LT_JG ) && hand.count == 0 &&
		   jk2::JediChooseHandPower( hand, jk2::RANK_ENSIGN ) && !jk2::JediChooseHandPower( hand, jk2::RANK_LT ) &&
		   hand.valid && hand.count == 2;
}

static bool CheckSpeedResponse( ) {
	IdleDraws draws = { { 6, 1, 0 }, { 7, 4, 10 }, 0, true };
	return !jk2::JediMatchSpeed( draws, 0, jk2::RANK_CAPTAIN, false, true, true, false ) &&
		   !jk2::JediMatchSpeed( draws, 2, jk2::RANK_CREWMAN, false, false, true, false ) &&
		   !jk2::JediMatchSpeed( draws, 1, jk2::RANK_CAPTAIN, false, true, true, false ) &&
		   !jk2::JediMatchSpeed( draws, 0, jk2::RANK_LT, true, false, false, false ) &&
		   !jk2::JediMatchSpeed( draws, 0, jk2::RANK_LT, true, false, true, true ) &&
		   jk2::JediMatchSpeed( draws, 0, jk2::RANK_LT, true, false, true, false ) && draws.count == 3 && draws.valid;
}

static bool CheckLowEvasion( ) {
	IdleDraws low  = { { 0, 0, 0 }, { 32768, 32768, 32768 }, 0, true };
	IdleDraws high = { { 32767, 32767, 32767 }, { 32768, 32768, 32768 }, 0, true };
	if ( jk2::JediCloseDefense( low, 0.49f, 24, 20 ) != 5 || jk2::JediCloseDefense( high, 0.49f, 24, 20 ) != 16 ||
		 jk2::JediCloseDefense( low, 0.5f, 55, 20 ) != 20 || jk2::JediCloseDefense( high, 0.5f, 55, 20 ) != 13 ||
		 jk2::JediCloseDefense( low, 1, 56, 4 ) != 2 || jk2::JediCloseDefense( high, 1, 56, 4 ) != 16 || !low.valid ||
		 !high.valid ) {
		return false;
	}

	IdleDraws draws = { { 0, 3, 0 }, { 11, 11, 3 }, 0, true };
	return jkx::JediSaberBusy( false, 301, true, false, false ) &&
		   jkx::JediSaberBusy( false, 301, false, false, true ) &&
		   !jkx::JediSaberBusy( true, 301, false, true, false ) &&
		   !jkx::JediSaberBusy( false, 300, true, true, true ) && jk2::JediEvasionCharge( 320, true, true ) == 0 &&
		   jk2::JediEvasionCharge( 225, true, true ) == 225 && jk2::JediEvasionCharge( 320, true, false ) == 320 &&
		   jk2::JediEvasionCharge( 225, false, false ) == 0 && jk2::JediEvasionCharge( 320, false, false ) == 0 &&
		   jk2::JediEvasionCharge( 0, true, false ) == 0 && jk2::JediLowJump( draws, jk2::RANK_LT_JG, true ) == 225 &&
		   draws.count == 0 && jk2::JediLowJump( draws, jk2::RANK_CREWMAN, false ) == 320 &&
		   jk2::JediLowJump( draws, jk2::RANK_COMMANDER, true ) == 320 && draws.valid && draws.count == 3;
}

static bool CheckRankStyles( ) {
	IdleDraws draws = { { 0, 1, 2 }, { 3, 3, 3 }, 0, true };
	if ( jk2::JediOpeningStyle( draws, 5, true, jk2::RANK_CIVILIAN, false, false, 2 ) != 5 ||
		 jk2::JediOpeningStyle( draws, 0, true, jk2::RANK_ENSIGN, true, false, 2 ) != 2 ||
		 jk2::JediOpeningStyle( draws, 0, true, jk2::RANK_LT, false, false, 2 ) != 3 ||
		 jk2::JediOpeningStyle( draws, 0, false, jk2::RANK_LT, false, true, 2 ) != 2 || draws.count != 0 ||
		 jk2::JediOpeningStyle( draws, 0, true, jk2::RANK_LT, true, false, 2 ) != 1 ||
		 jk2::JediOpeningStyle( draws, 0, false, jk2::RANK_CIVILIAN, false, false, 2 ) != 2 ||
		 jk2::JediOpeningStyle( draws, 0, false, jk2::RANK_LT, false, false, 2 ) != 3 || !draws.valid ||
		 draws.count != 3 ) {
		return false;
	}
	return jk2::JediSaberStyle( true, jk2::RANK_CIVILIAN, 3, 3 ) == 1 &&
		   jk2::JediSaberStyle( true, jk2::RANK_LT_JG, 2, 3 ) == 1 &&
		   jk2::JediSaberStyle( true, jk2::RANK_CREWMAN, 1, 1 ) == 2 &&
		   jk2::JediSaberStyle( true, jk2::RANK_ENSIGN, 3, 3 ) == 2 &&
		   jk2::JediSaberStyle( true, jk2::RANK_LT, 3, 2 ) == 2 &&
		   jk2::JediSaberStyle( false, jk2::RANK_CIVILIAN, 3, 3 ) == 3 &&
		   jk2::JediSaberStyle( false, jk2::RANK_ENSIGN, 0, 2 ) == 1;
}

static bool CheckDuckDecisions( ) {
	using jk2::guardSide_t;
	IdleDraws draws = { { 6, 0, 1000 }, { 7, 5, 1001 }, 0, true };
	if ( jk2::JediTimerActive( 0, 0 ) || !jk2::JediTimerActive( 500, 499 ) || !jk2::JediTimerActive( 500, 500 ) ||
		 jk2::JediTimerActive( 500, 501 ) ||
		 jk2::JediDuckDuration( draws, 10, guardSide_t::UPPER_RIGHT, true, true ) != 0 ||
		 jk2::JediDuckDuration( draws, -22, guardSide_t::LOWER_LEFT, false, true ) != 0 ||
		 jk2::JediDuckDuration( draws, -10, guardSide_t::TOP, false, false ) != 0 ||
		 jk2::JediDuckDuration( draws, -5, guardSide_t::UPPER_RIGHT, false, true ) != 0 ||
		 jk2::JediDuckDuration( draws, 10, guardSide_t::TOP, false, true ) != 1500 || !draws.valid ||
		 draws.count != 3 ) {
		return false;
	}
	IdleDraws direct = { { 0, 400, 0 }, { 1001, 1001, 3 }, 0, true };
	return jk2::JediDuckDuration( direct, 6, guardSide_t::UPPER_LEFT, false, true ) == 500 &&
		   jk2::JediDuckDuration( direct, -10, guardSide_t::TOP, true, true ) == 900 &&
		   jk2::JediReCalcParryTime( direct, 1, jk2::RANK_LT, false, jk2::jediDefense_t::DUCK_PARRY ) == 150 &&
		   direct.valid && direct.count == 3;
}

static bool CheckFailedStrafe( ) {
	using jk2::jediEvade_t;
	IdleDraws rolls = { { 0, 1, 2 }, { 3, 3, 3 }, 0, true };
	if ( jk2::JediFailedStrafe( rolls, false, false, 80, true, 3, true, true, true ) != jediEvade_t::NONE ||
		 jk2::JediFailedStrafe( rolls, true, false, 200, false, 10, false, true, true ) != jediEvade_t::JUMP ||
		 rolls.count != 0 ) {
		return false;
	}
	if ( jk2::JediFailedStrafe( rolls, false, true, 200, false, 3, true, true, true ) != jediEvade_t::PUSH ||
		 rolls.count != 2 ) {
		return false;
	}
	return jk2::JediFailedStrafe( rolls, false, false, 79, true, 4, false, true, true ) == jediEvade_t::BLOCK &&
		   rolls.count == 3 && rolls.valid;
}

struct AlertSample {
	jkx::alertType_t  type;
	jkx::alertLevel_t level;
	float			  radius;
	float			  distanceSquared;
	bool			  needLOS;
	bool			  inView;
	bool			  visible;
	bool			  hasOwner = true;
	int				  id		   = 0;
	int				  ownerSpawnId = 1;
};

struct AlertListener {
	float earshot;
	float visrange;

	bool HasOwner( const AlertSample &event ) const {
		return event.hasOwner;
	}

	float DistanceSquared( const AlertSample &event ) const {
		return event.distanceSquared;
	}

	bool InFOV( const AlertSample &event ) const {
		return event.inView;
	}

	bool ClearLOS( const AlertSample &event ) const {
		return event.visible;
	}
};

static bool CheckAlertSenses( ) {
	using jkx::alertType_t;
	using jkx::alertLevel_t;
	const AlertListener listener = { 10, 20 };
	static_assert( jkx::AlertID( jkx::GAME_JK2, alertType_t::SOUND, 4 ) == 4 );
	static_assert( jkx::AlertID( jkx::GAME_JK3, alertType_t::SOUND, 4 ) == 5 );
	static_assert( jkx::AlertID( jkx::GAME_JK3, alertType_t::SIGHT, 5 ) == 5 );
	AlertSample			events[] = {
		{ alertType_t::SOUND, alertLevel_t::DISCOVERED, 10, 100, false, false, false },
		{ alertType_t::SIGHT, alertLevel_t::DISCOVERED, 20, 400, false, true, true },
		{ alertType_t::SIGHT, alertLevel_t::DANGER, 20, 400, false, true, true },
		{ alertType_t::SIGHT, alertLevel_t::DANGER, 20, 400, false, true, true },
	};
	if ( jkx::BestAlertEvent( listener, events, 0 ) != -1 || jkx::BestAlertEvent( listener, events, 2 ) != 0 ||
		 jkx::BestAlertEvent( listener, events, 4 ) != 3 ) {
		return false;
	}
	for ( int i = 0; i < 4; ++i ) {
		events[ i ].id = 10 + i;
	}
	using jkx::alertSense_t;
	jkx::alertQuery_t query = { jkx::gameVariant_t::JK3SP, alertSense_t::SOUND, -1, 42 };
	if ( jkx::BestAlertEvent( listener, events, 4, -1, alertLevel_t::MINOR, false, query ) != 0 ) {
		return false;
	}
	query.sense = alertSense_t::SIGHT;
	if ( jkx::BestAlertEvent( listener, events, 2, -1, alertLevel_t::MINOR, false, query ) != 1 ) {
		return false;
	}
	query.sense		  = alertSense_t::BOTH;
	query.lastAlertID = 13;
	if ( jkx::BestAlertEvent( listener, events, 4, -1, alertLevel_t::MINOR, false, query ) != 0 ||
		 jkx::BestAlertEvent( listener, events, 4, 13, alertLevel_t::MINOR, false, query ) != 2 ) {
		return false;
	}
	query.lastAlertID		 = 10;
	events[ 3 ].ownerSpawnId = 42;
	if ( jkx::BestAlertEvent( listener, events, 4, -1, alertLevel_t::MINOR, false, query ) != -1 ) {
		return false;
	}
	query.variant = jkx::gameVariant_t::JK2SP;
	query.sense	  = alertSense_t::SOUND;
	if ( jkx::BestAlertEvent( listener, events, 4, 13, alertLevel_t::MINOR, false, query ) != 3 ||
		 jkx::BestAlertEvent( listener, events, 4, 3, alertLevel_t::MINOR, false, query ) != 2 ) {
		return false;
	}
	events[ 3 ].hasOwner = false;
	events[ 2 ].hasOwner = false;
	if ( jkx::BestAlertEvent( listener, events, 4, -1, alertLevel_t::DISCOVERED, true ) != 0 ||
		 jkx::BestAlertEvent( listener, events, 4, -1, alertLevel_t::DANGER, true ) != -1 ) {
		return false;
	}
	events[ 3 ].inView	= false;
	events[ 2 ].visible = false;
	events[ 0 ].needLOS = true;
	if ( jkx::BestAlertEvent( listener, events, 4 ) != 1 ) {
		return false;
	}
	events[ 1 ].radius			= 19;
	events[ 0 ].visible			= true;
	events[ 0 ].radius			= 11;
	events[ 0 ].distanceSquared = 101;
	return jkx::BestAlertEvent( listener, events, 4 ) == -1;
}

static bool CheckLockInput( ) {
	int gates = 0;
	int taps  = 0;
	for ( int sample = 0; sample < 4; ++sample ) {
		const int			   remaining = sample == 0 ? 5000 : 4999;
		const int			   rank		 = sample == 1 ? 2 : 3;
		const jk2::lockInput_t choice	 = jk2::JediLockInput(
			remaining, rank, sample == 3, jk2::RANK_LT, 1, false, false,
			[ & ]( int bound ) {
				++gates;
				return bound == 11 && sample == 2 ? 0 : 1;
			},
			[ & ]( ) {
				++taps;
				return 0.99f;
			} );
		const jk2::lockInput_t expected = sample < 2	? jk2::lockInput_t::ATTACK
										  : sample == 2 ? jk2::lockInput_t::PUSH
														: jk2::lockInput_t::WAIT;
		if ( choice != expected ) {
			return false;
		}
	}
	return gates == 2 && taps == 3;
}

static bool CheckProbeFlight( ) {
	return jkx::ProbeRouteHeight( -100 ) == -64 && jkx::ProbeRouteHeight( 25 ) == 25 &&
		   jkx::ProbeRouteHeight( 100 ) == 64 && !jkx::ProbeMayShoot( false, true ) &&
		   jkx::ProbeMayShoot( false, false ) && jkx::ProbeMayShoot( true, true ) &&
		   jkx::ProbeDelayMinimum( 0 ) == 500 && jkx::ProbeDelayMaximum( 0 ) == 3000 &&
		   jkx::ProbeDelayMinimum( 1 ) == 300 && jkx::ProbeDelayMaximum( 1 ) == 1500 &&
		   jkx::ProbeDelayMinimum( 2 ) == 500 && jkx::ProbeDelayMaximum( 2 ) == 2000 &&
		   jkx::ProbeDrops( 30, true, false, 0.5f ) && !jkx::ProbeDrops( 30, false, true, 0.5f ) &&
		   jkx::ProbeDrops( 30, false, true, 1.0f ) && !jkx::ProbeDrops( 30, false, false, 1.0f ) &&
		   jkx::ProbeDrops( 29, false, false, 1.0f ) && !jkx::ProbeDrops( 29, false, false, 0.999f ) &&
		   jkx::ProbeCombatHeight( 4, 8 ) == 4 && jkx::ProbeCombatHeight( 4, 9 ) == 6.5f &&
		   jkx::ProbeCombatHeight( 4, -24 ) == -6 && jkx::ProbeDecay( 1 ) == 0 && !jkx::ProbeCanStrafe( 0.9f ) &&
		   jkx::ProbeCanStrafe( 0.91f ) && !jkx::ProbeAdvances( 16384.75f ) && jkx::ProbeAdvances( 16385 );
}

static bool CheckGalakSaberDamage( ) {
	jk2::galakShield_t pickup;
	pickup.Raise( );
	if ( !pickup.PickupArmor( 1000, 25 ) || pickup.armor != 525 || !pickup.PickupArmor( 1000, 500 ) ||
		 pickup.armor != 1000 || pickup.PickupArmor( 1000, 25 ) ) {
		return false;
	}
	pickup.SaberDamage( 1000 );
	if ( pickup.NeedsClearance( 100, 0 ) || !pickup.PickupArmor( 1000, 50 ) || pickup.armor != 50 ||
		 pickup.NeedsClearance( 5101, 0 ) || pickup.rechargeTime != 5100 || pickup.rechargeCount != 1 ) {
		return false;
	}
	pickup.SaberDamage( 50 );
	if ( !pickup.NeedsClearance( 5101, 0 ) || !pickup.BreakGenerator( 26 ) || !pickup.PickupArmor( 1000, 25 ) ||
		 pickup.rechargeTime != 0 || pickup.armor != 25 ) {
		return false;
	}

	jk2::galakShield_t shield;
	shield.Raise( );
	for ( int i = 1; i <= 13; ++i ) {
		const int now = i * 100000;
		if ( shield.SaberDamage( 499 ) != 0 || shield.armor != 1 || shield.SaberDamage( 20 ) != 0 ||
			 shield.armor != 0 || shield.SaberDamage( 5 ) != 2 || shield.SaberDamage( 1 ) != 1 ) {
			return false;
		}
		const int deadline = now + ( i < 12 ? i : 12 ) * 5000;
		if ( shield.NeedsClearance( now, 0 ) || shield.NeedsClearance( deadline, 0 ) ||
			 !shield.NeedsClearance( deadline + 1, 0 ) || shield.armor != 0 ||
			 !shield.NeedsClearance( deadline + 100, 0 ) ) {
			return false;
		}
		shield.Raise( );
	}
	if ( shield.BreakGenerator( 26 ) ) {
		return false;
	}
	shield.SaberDamage( 500 );
	if ( shield.NeedsClearance( 100, 0 ) || shield.BreakGenerator( 25 ) || !shield.BreakGenerator( 26 ) ) {
		return false;
	}
	return !shield.NeedsClearance( 100, 25 ) && !shield.NeedsClearance( 999999, 26 ) && shield.rechargeTime == 0;
}

static bool CheckWeaponCharge( ) {
	const jkx::disruptorCommand_t held	 = jkx::DisruptorCommandMP( false, true, true, true, 127 );
	const jkx::disruptorCommand_t crouch = jkx::DisruptorCommandMP( false, true, true, true, -127 );
	const jkx::disruptorCommand_t cancel = jkx::DisruptorCommandMP( true, true, true, true, -127 );
	const jkx::disruptorCommand_t jump	 = jkx::DisruptorCommandMP( true, true, false, false, 127 );
	if ( !held.stop || !held.clearUp || held.cancel || held.unzoom || !crouch.stop || crouch.clearUp ||
		 !jkx::DisruptorCommandMP( false, true, false, true, 0 ).unzoom || cancel.stop || !cancel.clearUp ||
		 !cancel.cancel || cancel.unzoom || !jump.clearUp || jump.cancel || jump.unzoom ||
		 !jkx::DisruptorCommandMP( true, true, true, false, 127 ).cancel ||
		 jkx::DisruptorCommandMP( true, true, true, false, -127 ).cancel ||
		 jkx::DisruptorCommandMP( true, false, false, false, 127 ).clearUp ||
		 jkx::DisruptorRecoveryMP( 150, 16 ) != 1134 || jkx::DisruptorSlowMP( true, true, 150, 150 ) ||
		 !jkx::DisruptorSlowMP( true, true, 150, 151 ) || jkx::DisruptorSlowMP( false, true, 150, 151 ) ||
		 jkx::DisruptorSlowMP( true, false, 150, 151 ) || !jkx::DisruptorBlockedMP( true, true, true, 0 ) ||
		 jkx::DisruptorBlockedMP( true, true, false, -127 ) || jkx::DisruptorBlockedMP( false, true, true, 0 ) ||
		 jkx::DisruptorBlockedMP( true, false, true, 0 ) ) {
		return false;
	}
	jkx::disruptorScope_t scope;
	scope.Update( 100, true, true, true, false );
	scope.Update( 150, true, true, false, false );
	if ( !scope.active || scope.locked ) {
		return false;
	}
	scope.Update( 151, true, true, false, false );
	if ( !scope.locked || scope.stopTime != 151 ) {
		return false;
	}
	scope.Update( 152, true, false, false, true );
	if ( scope.active || scope.locked ) {
		return false;
	}
	if ( jkx::AutoSwitchCandidate( jkx::weapon_t::WP_ROCKET_LAUNCHER, jkx::weapon_t::WP_DET_PACK, true ) ||
		 jkx::AutoSwitchCandidate( jkx::weapon_t::WP_DET_PACK, jkx::weapon_t::WP_DET_PACK, false ) ||
		 !jkx::AutoSwitchCandidate( jkx::weapon_t::WP_TRIP_MINE, jkx::weapon_t::WP_DET_PACK, false ) ||
		 !jkx::AutoSwitchCandidate( jkx::weapon_t::WP_FLECHETTE, jkx::weapon_t::WP_DET_PACK, true ) ) {
		return false;
	}
	if ( jkx::thermalRule_t::Release( 5000 ) || !jkx::thermalRule_t::Release( 5001 ) ||
		 jkx::thermalRule_t::fuse != 3000 || jkx::thermalRule_t::warning != 500 ) {
		return false;
	}
	if ( !jkx::rocketLock_t::Retain( 1500, 1000 ) || jkx::rocketLock_t::Retain( 1501, 1000 ) ||
		 jkx::rocketLock_t::feedback != 600 || jkx::rocketLock_t::guidance != 750 ) {
		return false;
	}
	const jkx::fireRule_t shot	  = jkx::FireRule( jkx::weapon_t::WP_FLECHETTE, false );
	const jkx::fireRule_t grenade = jkx::FireRule( jkx::weapon_t::WP_FLECHETTE, true );
	if ( shot.energyPerShot != 10 || shot.fireTime != 700 || shot.numProjectiles != 5 || grenade.energyPerShot != 15 ||
		 grenade.fireTime != 800 || grenade.numProjectiles != 2 ||
		 jkx::FireRule( jkx::weapon_t::WP_BOWCASTER, false ).fireTime ||
		 jkx::FireRule( jkx::weapon_t::WP_REPEATER, false ).fireTime != 100 ) {
		return false;
	}
	const jkx::weapon_t weapons[] = { jkx::weapon_t::WP_BRYAR_PISTOL, jkx::weapon_t::WP_BOWCASTER,
									  jkx::weapon_t::WP_DEMP2, jkx::weapon_t::WP_DISRUPTOR };
	for ( jkx::weapon_t weapon : weapons ) {
		const jkx::chargeRule_t rule   = jkx::ChargeRule( weapon );
		const int				enough = rule.energyPerShot + rule.chargeSub;
		int						next   = 0;
		int						cost   = 0;
		if ( !rule.Hold( 100, 100, enough, next, cost ) || next != 100 + rule.chargeSubTime || cost ||
			 !rule.Hold( next, 100, enough, next, cost ) || cost || !rule.Hold( next + 1, 100, enough, next, cost ) ||
			 cost != rule.chargeSub || rule.Hold( next, 100, rule.energyPerShot, next, cost ) || cost ||
			 !rule.Hold( 100 + rule.maxCharge, 100, enough, next, cost ) || cost ||
			 !rule.Hold( 5100, 100, enough, next, cost ) ||
			 rule.Hold( 5101, 100, enough, next, cost ) == rule.timedRelease ) {
			return false;
		}
	}
	return true;
}

static bool CheckSaberThrow( ) {
	if ( jkx::SaberBlockFacing( 0, 1, true ) || jkx::SaberBlockFacing( 1, 0.6f, true ) ||
		 !jkx::SaberBlockFacing( 2, 0.5f, true ) || jkx::SaberBlockFacing( 2, 0.5f, false ) ||
		 !jkx::SaberBlockFacing( 3, -0.1f, true ) || jkx::SaberBlockFacing( 3, -0.25f, true ) ) {
		return false;
	}
	for ( int rank = 1; rank <= 3; rank++ ) {
		jkx::saberThrow_t flight;
		int				  power = 19;
		if ( flight.Launch( 100, rank, power ) || power != 19 ) {
			return false;
		}
		power = 100;
		if ( !flight.Launch( 100, rank, power ) || flight.Launch( 200, rank, power ) || power != 80 ||
			 flight.ShouldReturn( 600, 50, false ) || !flight.ShouldReturn( 601, 50, false ) ||
			 !flight.ShouldReturn( 350, 700 * rank, true ) || !flight.ShouldReturn( 6101, 50, true ) ||
			 flight.SteeringSpeed( 199, false ) || flight.SteeringSpeed( 200, false ) != ( rank == 1 ? 0 : 500 ) ||
			 flight.SteeringSpeed( 300, false ) || flight.SteeringSpeed( 301, false ) != ( rank == 3 ? 500 : 0 ) ||
			 ( rank == 2 && ( flight.SteeringSpeed( 600, false ) || flight.SteeringSpeed( 601, false ) != 500 ) ) ) {
			return false;
		}
		flight.Return( );
		if ( flight.SteeringSpeed( 601, true ) != ( rank == 3 ? 1200 : 700 ) ||
			 flight.SteeringSpeed( rank == 3 ? 651 : 801, true ) ||
			 flight.SteeringSpeed( rank == 3 ? 652 : 802, true ) != ( rank == 3 ? 1200 : 700 ) ||
			 flight.Catch( 803, 33 ) || !flight.Catch( 804, 32 ) || flight.Launch( 1104, rank, power ) ||
			 !flight.Launch( 1105, rank, power ) || power != 60 ) {
			return false;
		}
	}
	return true;
}

static_assert( jkx::SaberStrikeTick( 19984, 20096, 16 ) == 19984 );
static_assert( jkx::SaberStrikeTick( 19985, 20096, 16 ) == 20000 );
static_assert( jkx::SaberStrikeTick( 20097, 20096, 16 ) == 0 );
static_assert( jkx::SaberStrikeTick( 20096, 20096, 16 ) == 20096 );
static_assert( jkx::SaberAttackDenied( true, jkx::LS_READY, 22640, 22640 ) );
static_assert( !jkx::SaberAttackDenied( true, jkx::LS_READY, 22624, 22640 ) );
static_assert( !jkx::SaberAttackDenied( true, jkx::LS_R_L2R, 22880, 22640 ) );
static_assert( !jkx::SaberAttackDenied( false, jkx::LS_READY, 22880, 22640 ) );
static_assert( !jkx::SaberAttackDenied( true, jkx::LS_READY, 22880, -1 ) );
static_assert( jkx::ResetHeldSample( 2, 0, true, true ) );
static_assert( jkx::ResetHeldSample( 2, 15, true, true ) );
static_assert( !jkx::ResetHeldSample( 2, 7, false, true ) );
static_assert( jkx::ResetHeldSample( 2, 8, false, true ) );
static_assert( !jkx::ResetHeldSample( 2, 8, true, false ) );
static_assert( !jkx::ResetHeldSample( -1, 0, true, true ) );
static_assert( !jkx::ResetHeldSample( 2, 0, false, false ) );
static_assert( jkx::SaberSweepContinuous( 19568, 19568, 19584, 16 ) );
static_assert( jkx::SaberSweepContinuous( 19584, 19568, 19600, 16 ) );
static_assert( !jkx::SaberSweepContinuous( 19552, 19568, 19568, 16 ) );
static_assert( !jkx::SaberSweepContinuous( 19568, 19568, 19600, 16 ) );
static_assert( !jkx::SaberSweepContinuous( -1, -1, 15, 16 ) );
static_assert( jkx::SaberLegCommand( 21984, 21760, 22000, false ) );
static_assert( !jkx::SaberLegCommand( 21984, 21760, 22000, true ) );
static_assert( jkx::SaberLegCommand( 22000, 21760, 22000, true ) );
static_assert( !jkx::SaberLegCommand( 21744, 21760, 22000, false ) );
static_assert( !jkx::SaberLegCommand( 22016, 21760, 22000, false ) );
static_assert( !jkx::SaberLegCommand( 21984, -1, 22000, false ) );
static_assert( jkx::SaberReplayOwnsCut( jkx::LS_A_R2L, 22000, jkx::LS_A_R2L, 22000, -1, 22080 ) );
static_assert( jkx::SaberReplayOwnsCut( jkx::LS_A_R2L, 22000, jkx::LS_R_TR2BL, 22304, 22000, 22080 ) );
static_assert( !jkx::SaberReplayOwnsCut( jkx::LS_A_R2L, 22000, jkx::LS_R_TR2BL, 22304, 21984, 22080 ) );
static_assert( !jkx::SaberReplayOwnsCut( jkx::LS_A_R2L, 22000, jkx::LS_R_TR2BL, 22304, 22000, 22304 ) );
static_assert( !jkx::SaberReplayOwnsCut( jkx::LS_A_R2L, 22000, jkx::LS_A_R2L, 22400, -1, 22080 ) );
static_assert( !jkx::SaberReplayOwnsCut( jkx::LS_A_R2L, 22000, jkx::LS_READY, 0, -1, 22080 ) );
static_assert( jkx::SaberReplayIntercept( jkx::saberContact_t::HIT, 0.30f, 0.0767f ) );
static_assert( !jkx::SaberReplayIntercept( jkx::saberContact_t::HIT, 0.0767f, 0.30f ) );
static_assert( jkx::SaberReplayIntercept( jkx::saberContact_t::HIT, 0.30f, 0.30f ) );
static_assert( !jkx::SaberReplayIntercept( jkx::saberContact_t::CLASH, 1.0f, 0.1f ) );
static_assert( !jkx::SaberReplayIntercept( jkx::saberContact_t::BODY_PARRY, 1.0f, 0.1f ) );
static_assert( !jkx::SaberReplayIntercept( jkx::saberContact_t::MISS, 1.0f, 1.0f ) );
static_assert( !jkx::NeedsGuardSweep( 5.48f, 0, false ) );
static_assert( jkx::NeedsGuardSweep( 8.0f, 0, false ) );
static_assert( jkx::NeedsGuardSweep( 7.0f, 1, true ) );
static_assert( jkx::SaberStrikeCorrection( jkx::LS_R_L2R, 20864, jkx::LS_R_R2L, 21088, 20784 ) );
static_assert( !jkx::SaberStrikeCorrection( jkx::LS_R_L2R, 20783, jkx::LS_R_R2L, 21088, 20784 ) );
static_assert( !jkx::SaberStrikeCorrection( jkx::LS_R_L2R, 20864, jkx::LS_A_R2L, 21088, 20784 ) );
static_assert( !jkx::SaberStrikeCorrection( jkx::LS_R_L2R, 20864, jkx::LS_R_R2L, 21088, -1 ) );
static_assert( jkx::SaberRecoveryCorrection( jkx::LS_R_L2R, 19934, jkx::LS_R_L2R, 19712 ) );
static_assert( !jkx::SaberRecoveryCorrection( jkx::LS_R_L2R, 19712, jkx::LS_R_L2R, 19712 ) );
static_assert( !jkx::SaberRecoveryCorrection( jkx::LS_R_L2R, 19934, jkx::LS_R_T2B, 19712 ) );
static_assert( !jkx::SaberRecoveryCorrection( jkx::LS_A_T2B, 19934, jkx::LS_A_T2B, 19712 ) );
static_assert( jkx::SaberClashWound( jkx::saberContact_t::CLASH, 60, 2, 2 ) );
static_assert( !jkx::SaberClashWound( jkx::saberContact_t::CLASH, 60, 2, 3 ) );
static_assert( !jkx::SaberClashWound( jkx::saberContact_t::CLASH, 5, 2, 1 ) );
static_assert( !jkx::SaberClashWound( jkx::saberContact_t::BODY_PARRY, 60, 2, 1 ) );
static_assert( jkx::SaberJumpAttack( 2, jkx::LS_READY, 0, false, 127, 0, 101 ) );
static_assert( !jkx::SaberJumpAttack( 2, jkx::LS_READY, 0, false, 127, 0, 100 ) );
static_assert( !jkx::SaberJumpAttack( 2, jkx::LS_READY, 0, true, 127, 127, 150 ) );
static_assert( jkx::SaberJumpAttack( 2, jkx::LS_A_T2B, 499, true, -127, 0, 0 ) );
static_assert( !jkx::SaberJumpAttack( 2, jkx::LS_A_T2B, 500, true, 127, 0, 0 ) );
static_assert( !jkx::SaberJumpAttack( 3, jkx::LS_A_T2B, 1, true, 0, 0, 0 ) );
static_assert( jkx::SaberJumpAttack( 3, jkx::LS_A_T2B, 1, true, 127, 0, 0 ) );
static_assert( !jkx::SaberJumpAttack( 3, jkx::LS_A_T2B, 1, false, 127, 0, 0 ) );
static_assert( jkx::SaberFlipSpeed( 50 ) == 400 && jkx::SaberFlipSpeed( -50 ) == 325 &&
			   jkx::SaberFlipSpeed( -200 ) == 200 );
static_assert( jkx::RearSaberAttack( 1, true, true ) == jkx::LS_A_BACKSTAB );
static_assert( jkx::RearSaberAttack( 2, false, true ) == jkx::LS_A_BACK );
static_assert( jkx::RearSaberAttack( 3, false, true ) == jkx::LS_A_BACK );
static_assert( jkx::RearSaberAttack( 2, true, true ) == jkx::LS_A_BACK_CR );
static_assert( jkx::RearSaberAttack( 3, true, false ) == jkx::LS_NONE );
static_assert( jkx::NeutralSaberAttack( 0 ) == jkx::LS_A_TL2BR );
static_assert( jkx::NeutralSaberAttack( 32768 ) == jkx::LS_A_BR2TL );
static_assert( jkx::NeutralSaberAttack( -1 ) == jkx::LS_A_TR2BL );
static_assert( jkx::NeutralSaberAttack( 65536 ) == jkx::LS_A_TL2BR );

namespace {
struct timerFixture_t {
	bool present;
	int	 deadline;

	void SetInt( const char *, int value ) {
		present	 = true;
		deadline = value;
	}

	bool GetInt( const char *, const char *, int &value ) const {
		value = deadline;
		return present;
	}

	void Delete( const char * ) {
		present = false;
	}
};

struct deathTimerFixture_t {
	bool duck;
	bool flee;
	bool unrelated;

	void Delete( const char *key ) {
		if ( !std::strcmp( key, "saberDuckUntil" ) ) {
			duck = false;
		} else if ( !std::strcmp( key, "flee" ) ) {
			flee = false;
		} else {
			unrelated = false;
		}
	}
};

static bool CheckNPCClocksJK3MP( ) {
	struct clocks_t {
		timerFixture_t duck		 = { true, 0 };
		timerFixture_t attack	 = { true, 500 };
		timerFixture_t velocity	 = { true, 700 };
		timerFixture_t push		 = { true, 2000 };
		timerFixture_t unrelated = { true, 123 };

		timerFixture_t *Find( const char *name ) {
			if ( !std::strcmp( name, "duck" ) ) {
				return &duck;
			}
			if ( !std::strcmp( name, "attack_dmg2" ) ) {
				return &attack;
			}
			if ( !std::strcmp( name, "scriptVelocityUntil" ) ) {
				return &velocity;
			}
			if ( !std::strcmp( name, "pushVecTime" ) ) {
				return &push;
			}
			return !std::strcmp( name, "respawnTime" ) ? &unrelated : nullptr;
		}

		bool GetInt( const char *name, const char *fallback, int &value ) {
			timerFixture_t *entry = Find( name );
			return entry && entry->GetInt( name, fallback, value );
		}

		void SetInt( const char *name, int value ) {
			Find( name )->SetInt( name, value );
		}

		void Delete( const char *name ) {
			timerFixture_t *entry = Find( name );
			if ( entry ) {
				entry->Delete( name );
			}
		}
	} timers;

	jkx::ShiftNPCTimersJK3MP( timers, 150 );
	if ( timers.duck.deadline != 150 || timers.attack.deadline != 650 || timers.unrelated.deadline != 123 ||
		 jkx::TimerStart( timers.duck, "duck", 150, 500 ) || !jkx::TimerStart( timers.duck, "duck", 151, 500 ) ) {
		return false;
	}
	jkx::TimerClear( timers, jkx::arenaTimersJK3MP );
	return !timers.duck.present && !timers.attack.present && timers.unrelated.present && timers.velocity.present &&
		   timers.velocity.deadline == 850 && timers.push.present && timers.push.deadline == 2150 &&
		   !jkx::TimerDone2( timers.attack, "attack_dmg2", 900, true );
}
}

static bool CheckRemoteSaber( ) {
	struct renderFixture_t {
		int	 released[ 8 ] = { };
		bool invalid	   = false;

		void FreeEntityDef( int handle ) {
			if ( handle < 0 || handle >= 8 ) {
				invalid = true;
				return;
			}
			++released[ handle ];
		}
	} world;

	struct bladeFixture_t {
		bool visible = true;

		void Clear( ) {
			visible = false;
		}
	};

	bladeFixture_t	primary;
	bladeFixture_t	staff;
	bladeFixture_t	dual;
	bladeFixture_t *others[ 2 ][ 8 ] = { };
	others[ 0 ][ 1 ]				 = &staff;
	others[ 1 ][ 7 ]				 = &dual;
	int offhand						 = 0;
	int thrown						 = 5;
	int firstPerson					 = 7;
	// EVENT_SPECTATE can repeat ClientStale before another snapshot.
	jkx::ClearRemoteSaber( world, primary, others, offhand, thrown, firstPerson );
	jkx::ClearRemoteSaber( world, primary, others, offhand, thrown, firstPerson );
	return !primary.visible && !staff.visible && !dual.visible && !world.invalid && world.released[ 0 ] == 1 &&
		   world.released[ 5 ] == 1 && world.released[ 7 ] == 1 && offhand == -1 && thrown == -1 && firstPerson == -1;
}

static bool CheckAcademyTaunts( ) {
	struct voice_t {
		jkx::taunt_t command;
		bool		 first;
		const char	*bank[ 4 ];
	};

	const voice_t voices[] = { { jkx::TAUNT_TAUNT, true, { "anger" } },
							   { jkx::TAUNT_TAUNT, false, { "taunt", "anger" } },
							   { jkx::TAUNT_FLOURISH, true, { "deflect", "gloat", "anger" } },
							   { jkx::TAUNT_FLOURISH, false, { "gloat", "deflect", "anger" } },
							   { jkx::TAUNT_GLOAT, false, { "victory" } },
							   { jkx::TAUNT_BOW, false, { nullptr } },
							   { jkx::TAUNT_MEDITATE, false, { nullptr } } };
	for ( const voice_t &voice : voices ) {
		for ( int i = 0; i < 4; ++i ) {
			const char *bank = jkx::DuelTauntBankJK3( voice.command, voice.first, i );
			if ( bank ? !voice.bank[ i ] || strcmp( bank, voice.bank[ i ] ) : voice.bank[ i ] != nullptr ) {
				return false;
			}
		}
	}

	struct choice_t {
		jkx::taunt_t command;
		bool		 saber;
		int			 style;
		const char	*clip;
		int			 blades;
	};

	const choice_t choices[] = { { jkx::TAUNT_TAUNT, false, 1, "BOTH_ENGAGETAUNT", 0 },
								 { jkx::TAUNT_TAUNT, true, 1, "BOTH_GESTURE1", -1 },
								 { jkx::TAUNT_TAUNT, true, 5, "BOTH_GESTURE1", -1 },
								 { jkx::TAUNT_TAUNT, true, 2, "BOTH_ENGAGETAUNT", 0 },
								 { jkx::TAUNT_TAUNT, true, 4, "BOTH_ENGAGETAUNT", 0 },
								 { jkx::TAUNT_TAUNT, true, 6, "BOTH_DUAL_TAUNT", 1 },
								 { jkx::TAUNT_TAUNT, true, 7, "BOTH_STAFF_TAUNT", 1 },
								 { jkx::TAUNT_BOW, true, 7, "BOTH_BOW", -1 },
								 { jkx::TAUNT_MEDITATE, true, 2, "BOTH_MEDITATE", -1 },
								 { jkx::TAUNT_FLOURISH, true, 4, "BOTH_SHOWOFF_STRONG", 1 },
								 { jkx::TAUNT_FLOURISH, true, 6, "BOTH_SHOWOFF_DUAL", 1 },
								 { jkx::TAUNT_GLOAT, true, 5, "BOTH_VICTORY_FAST", 0 },
								 { jkx::TAUNT_GLOAT, true, 2, "BOTH_VICTORY_MEDIUM", 0 },
								 { jkx::TAUNT_GLOAT, false, 3, "BOTH_VICTORY_STRONG", 1 },
								 { jkx::TAUNT_GLOAT, true, 7, "BOTH_VICTORY_STAFF", 1 } };
	for ( const choice_t &choice : choices ) {
		const jkx::tauntAnim_t result = jkx::TauntAnimJK3( choice.command, choice.saber, choice.style );
		if ( !result.clip || strcmp( result.clip, choice.clip ) || result.blades != choice.blades ) {
			return false;
		}
	}
	return !jkx::TauntAnimJK3( jkx::TAUNT_FLOURISH, false, 2 ).clip &&
		   !jkx::TauntAnimJK3( jkx::TAUNT_GLOAT, true, 8 ).clip;
}

#include "src/game/jkx/entity/TargetActions.h"
#include "src/game/jkx/jk3mp/script/ScriptRestart.h"
#include "src/game/jkx/sp/Inventory.h"
#include "M3RunnerTest.inl"
#include "src/game/jkx/script/Association.h"

static_assert( *jkx::ScriptAlias( jkx::GAME_JK2, true, "", "", false ) == 'k' );
static_assert( *jkx::ScriptAlias( jkx::GAME_JK3, true, "", "", false ) == 'p' );
static_assert( *jkx::ScriptAlias( jkx::GAME_JK3, false, "direct", "fallback", true ) == 'd' );
static_assert( *jkx::ScriptAlias( jkx::GAME_JK2, false, "", "fallback", true ) == 'f' );
static_assert( !*jkx::ScriptAlias( jkx::GAME_JK3, false, "", "plain", false ) );
static_assert( !*jkx::ScriptAlias( jkx::TITLE_UNSET, true, "direct", "fallback", true ) );
#include "ItemActivationTest.inl"

static_assert( jkx::MovementTargetSP( true, 1, false ) == jkx::movementTarget_t::WORLD );
static_assert( jkx::MovementTargetSP( false, 1, true ) == jkx::movementTarget_t::NONE );
static_assert( jkx::MovementTargetSP( true, 0, false ) == jkx::movementTarget_t::NONE );
static_assert( jkx::MovementTargetSP( false, 0, true ) == jkx::movementTarget_t::ACTOR );
static_assert( jkx::TargetFrictionSP( jkx::GAME_JK2, 2, true ) == 6 );
static_assert( jkx::TargetFrictionSP( jkx::GAME_JK3, 2, true ) == 2 );
static_assert( jkx::TargetFrictionSP( jkx::GAME_JK2, 0, false ) == 0 );

static_assert( jkx::TargetGiveVisible( false, true, false ) );
static_assert( !jkx::TargetGiveVisible( false, true, true ) );
static_assert( !jkx::TargetGiveVisible( false, false, true ) );
static_assert( !jkx::TargetGiveVisible( true, true, false ) );
static_assert( !jkx::TargetGiveVisible( true, false, true ) );
static_assert( jkx::TargetGiveVisible( true, false, false ) );
static_assert( jkx::TargetScriptAuthority( jkx::gameVariant_t::JK2SP, false ) );
static_assert( jkx::TargetScriptAuthority( jkx::gameVariant_t::JK3SP, false ) );
static_assert( !jkx::TargetScriptAuthority( jkx::gameVariant_t::NONE, false ) );
static_assert( !jkx::TargetScriptAuthority( jkx::gameVariant_t::JK2MP, false ) );
static_assert( !jkx::TargetScriptAuthority( jkx::gameVariant_t::JK3MP, true ) );
static_assert( jkx::TargetScriptAuthority( jkx::gameVariant_t::JK3MP, false ) );
static_assert( !jkx::RetainArenaCallbackJK3MP( 0, 0 ) );
static_assert( !jkx::RetainArenaCallbackJK3MP( 2, 2 ) );
static_assert( !jkx::RetainArenaCallbackJK3MP( 2, -1 ) );
static_assert( jkx::RetainArenaCallbackJK3MP( 0, 2 ) );
static_assert( jkx::RetainArenaCallbackJK3MP( 2, 0 ) );
static_assert( jkx::RetainArenaProgramJK3MP( jkx::gameVariant_t::JK3MP, true, 0, true ) );
static_assert( jkx::RetainArenaProgramJK3MP( jkx::gameVariant_t::JK3MP, true, 2, true ) );
static_assert( !jkx::RetainArenaProgramJK3MP( jkx::gameVariant_t::JK3MP, true, -1, true ) );
static_assert( !jkx::RetainArenaProgramJK3MP( jkx::gameVariant_t::JK3MP, false, 1, true ) );
static_assert( !jkx::RetainArenaProgramJK3MP( jkx::gameVariant_t::JK3MP, true, 1, false ) );
static_assert( !jkx::RetainArenaProgramJK3MP( jkx::gameVariant_t::JK2MP, true, 1, true ) );
static_assert( !jkx::RetainArenaProgramJK3MP( jkx::gameVariant_t::JK3SP, true, 0, true ) );
static_assert( !jkx::RetainArenaProgramJK3MP( jkx::gameVariant_t::JK2SP, true, 0, true ) );
static_assert( jkx::UsableReturnsSolid( jkx::gameVariant_t::JK3MP, 0, false, false ) );
static_assert( !jkx::UsableReturnsSolid( jkx::gameVariant_t::JK3MP, 1, true, false ) );
static_assert( !jkx::UsableReturnsSolid( jkx::gameVariant_t::JK3SP, 0, true, true ) );
static_assert( jkx::UsableReturnsSolid( jkx::gameVariant_t::JK2SP, 1, true, false ) );
static_assert( jkx::CanUseBrushMP( true, true, false ) );
static_assert( !jkx::CanUseBrushMP( true, false, true ) );
static_assert( !jkx::CanUseBrushMP( false, true, false ) );

// Full ordinary stacks leave the target available for another receiver.
// Loose goodie keys do not use the five security key slots or the stack cap.
static_assert( jkx::CanTakeHoldableNPCSP( 4, false, false ) );
static_assert( !jkx::CanTakeHoldableNPCSP( 5, false, false ) );
static_assert( !jkx::CanTakeHoldableNPCSP( 6, false, false ) );
static_assert( jkx::CanTakeHoldableNPCSP( 5, true, false ) );
static_assert( !jkx::CanTakeHoldableNPCSP( 0, true, true ) );

// The same low bits select opposing teams in Outcast and block or
// admit NPCs regardless of allegiance in Academy.
static_assert( !jkx::TargetGiveNPCSP( jkx::GAME_JK2, 0, true, false, false ) );
static_assert( jkx::TargetGiveNPCSP( jkx::GAME_JK2, 2, true, false, false ) );
static_assert( !jkx::TargetGiveNPCSP( jkx::GAME_JK2, 2, false, false, false ) );
static_assert( jkx::TargetGiveNPCSP( jkx::GAME_JK2, 4, false, false, false ) );
static_assert( !jkx::TargetGiveNPCSP( jkx::GAME_JK2, 6, true, false, false ) );
static_assert( !jkx::TargetGiveNPCSP( jkx::GAME_JK3, 2, true, false, false ) );
static_assert( jkx::TargetGiveNPCSP( jkx::GAME_JK3, 4, true, false, false ) );
static_assert( jkx::TargetGiveNPCSP( jkx::GAME_JK3, 4, false, false, false ) );
static_assert( !jkx::TargetGiveNPCSP( jkx::GAME_JK3, 6, false, false, false ) );
static_assert( !jkx::TargetGiveNPCSP( jkx::GAME_JK3, 4, true, true, false ) );
static_assert( jkx::TargetGiveNPCSP( jkx::GAME_JK3, 0, true, true, true ) );
static_assert( jkx::TargetGivePlayerSP( jkx::GAME_JK2, 128, false, 0, false, false ) );
static_assert( !jkx::TargetGivePlayerSP( jkx::GAME_JK3, 128, false, 0, false, false ) );
static_assert( jkx::TargetGivePlayerSP( jkx::GAME_JK3, 128, true, 0, false, false ) );
static_assert( !jkx::TargetGivePlayerSP( jkx::GAME_JK3, 4, true, 0, false, false ) );
static_assert( !jkx::TargetGivePlayerSP( jkx::GAME_JK2, 4, true, 0, false, false ) );
static_assert( !jkx::TargetGivePlayerSP( jkx::GAME_JK2, 0, true, 1, false, false ) );
static_assert( !jkx::TargetGivePlayerSP( jkx::GAME_JK3, 0, true, 0, true, false ) );
static_assert( !jkx::TargetGivePlayerSP( jkx::GAME_JK3, 0, true, 0, false, true ) );

static_assert( jkx::TargetScore( 0 ) == 1 && jkx::TargetScore( -9 ) == -9 );
static_assert( jkx::TargetKill( true, 3 ) == jkx::targetKill_t::TELEFRAG );
static_assert( jkx::TargetKill( false, 3 ) == jkx::targetKill_t::FALL );
static_assert( jkx::TargetKill( false, 2 ) == jkx::targetKill_t::SHOCK );
static_assert( jkx::TargetKill( false, 0 ) == jkx::targetKill_t::UNKNOWN );
static_assert( jkx::PrintAudience( true, true, 7 ) == jkx::printAudience_t::PRIVATE );
static_assert( jkx::PrintAudience( true, false, 7 ) == jkx::printAudience_t::TEAMS );
static_assert( jkx::PrintAudience( true, false, 4 ) == jkx::printAudience_t::ALL );
static_assert( jkx::PrintAudience( false, true, 0 ) == jkx::printAudience_t::PRIVATE );

static constexpr bool CheckTargetPrintDelay( ) {
	int deadline = 0;
	return jkx::TargetPrintDue( jkx::gameVariant_t::JK3MP, 50, 250, deadline ) && deadline == 300 &&
		   !jkx::TargetPrintDue( jkx::gameVariant_t::JK3MP, 300, 250, deadline ) &&
		   jkx::TargetPrintDue( jkx::gameVariant_t::JK2MP, 300, 250, deadline ) && deadline == 300 &&
		   jkx::TargetPrintDue( jkx::gameVariant_t::JK3MP, 301, 250, deadline ) && deadline == 551;
}

static_assert( CheckTargetPrintDelay( ) );

#include "PanelTest.inl"
#include "TurretTest.inl"
#include "TurretMPTest.inl"
#include "EmplacedSPTest.inl"
#include "EmplacedBurstTest.inl"
#include "EmplacedMPTest.inl"
#include "DispenserTest.inl"
#include "EWebTest.inl"
#include "src/game/jkx/vehicle/EmplacedControl.h"
static_assert( !jkx::ExitEmplacedWeapon( false, true, false, 0, 1 ) );
static_assert( jkx::ExitEmplacedWeapon( true, true, false, 0, 1 ) );
static_assert( jkx::ExitEmplacedWeapon( false, true, false, -1, 0 ) );
static_assert( !jkx::ExitEmplacedWeapon( true, false, true, -1, 1 ) );
static_assert( jkx::EmplacedAbsorbsDamage( false, true ) );
static_assert( !jkx::EmplacedAbsorbsDamage( true, true ) );
static_assert( !jkx::EmplacedAbsorbsDamage( false, false ) );
static_assert( jkx::EWebExitRadius( 40, 32, 24 ) == 42 );
static_assert( jkx::EWebExitRadius( 41, 32, 24 ) == 49 );
#include "MapShooterTest.inl"
#include "WeaponShooterTest.inl"

#include "src/game/jkx/jk3sp/weapon/Noghri.h"

#include "src/game/jkx/jk3mp/Jetpack.h"
#include "src/game/jkx/mp/Deployable.h"

#include "../../../src/game/jkx/sp/NPCCharge.h"
#include "F5SPTest.inl"
#include "F5MPTest.inl"
#include "F6NetworkTest.inl"
#include "F6MPTest.inl"
#include "F6DefenseTest.inl"
#include "F6DodgeTest.inl"
#include "F6SPTest.inl"
#include "F7TeamTest.inl"
#include "F7SPTest.inl"
#include "F7MPTest.inl"
#include "F8SPTest.inl"
#include "F8MPTest.inl"
#include "F8GlowTest.inl"
#include "F9MPTest.inl"
#include "R2ReplayTest.inl"
#include "F9SPTest.inl"
#include "GripAbsorbTest.inl"
#include "ShooterFollowupTest.inl"
#include "F9CounterTest.inl"
#include "F9PushTest.inl"
#include "ARevisitRocketTest.inl"
#include "ARevisitSPTest.inl"
#include "ARevisitRollTest.inl"
#include "PrivateDuelTest.inl"
#include "ARevisitMPTest.inl"
#include "src/game/jkx/gamesys/ForceInput.h"

static_assert( jkx::CycleInventoryForForce( gameVariant_t::JK3MP, true, true ) );
static_assert( jkx::CycleInventoryForForce( gameVariant_t::JK3MP, false, false ) );
static_assert( !jkx::CycleInventoryForForce( gameVariant_t::JK3MP, false, true ) );
static_assert( !jkx::CycleInventoryForForce( gameVariant_t::JK2MP, true, false ) );
static_assert( !jkx::CycleInventoryForForce( gameVariant_t::JK3SP, true, false ) );
static_assert( jkx::LearnHolocronSP( 0, 0, false ) && !jkx::LearnHolocronSP( 0, 0, true ) );
static_assert( jkx::LearnHolocronSP( 3, 2, true ) && !jkx::LearnHolocronSP( 2, 3, true ) );
static_assert( !jkx::LearnHolocronSP( -1, 0, false ) && !jkx::LearnHolocronSP( 4, 0, false ) );
#include "F5NetworkTest.inl"
#include "AddressFilterTest.inl"
#include "PasswordTest.inl"
#include "AdmissionTest.inl"
#include "UserInfoTest.inl"
#include "G0DuelSettingsTest.inl"
#include "G0LogSettingsTest.inl"
#include "G0TraceSettingsTest.inl"
#include "R0AdmissionTest.inl"
#include "SnapshotOwnerTest.inl"
#include "CampaignSnapshotTest.inl"
#include "NetHealthTest.inl"

#include "PredictTriggerTest.inl"
#include "PosedTraceTest.inl"
#include "src/game/jkx/jk3mp/SaberContact.h"
static_assert( jkx::ReplayMaskJK3MP( 3, 0, false, false ) == 3 );
static_assert( jkx::ReplayMaskJK3MP( 1, 1, false, false ) == 257 );
static_assert( jkx::ReplayMaskJK3MP( 1, 1, true, false ) == 1 );
static_assert( jkx::ReplayMaskJK3MP( 1, 1, false, true ) == 1 );
#include "CommandRandomTest.inl"
#include "RecoilReplayTest.inl"
#include "src/game/jkx/mp/Jump.h"
static_assert( jkx::FallCueMP( 0, false, false ) == jkx::fallCueMP_t::None );
static_assert( jkx::FallCueMP( 44, false, false ) == jkx::fallCueMP_t::Land );
static_assert( jkx::FallCueMP( 45, false, false ) == jkx::fallCueMP_t::VoiceSplat );
static_assert( jkx::FallCueMP( 14, false, true ) == jkx::fallCueMP_t::Object );
static_assert( jkx::FallCueMP( 15, false, true ) == jkx::fallCueMP_t::Splat );
static_assert( jkx::FallCueMP( 25, true, true ) == jkx::fallCueMP_t::Object );
static_assert( jkx::FallCueMP( 26, true, true ) == jkx::fallCueMP_t::Splat );

#include "M8MotionTest.inl"
#include "M8WorldTest.inl"
#include "M8AnimationTest.inl"
#include "M9CameraTest.inl"
#include "M9RemoteTest.inl"
#include "M9FreezeTest.inl"
#include "M12GuiltTest.inl"
#include "M12VictoryTest.inl"
#include "M12QuotaTest.inl"
#include "M13TravelTest.inl"
#include "M13SelectionTest.inl"
#include "M11ThreatTest.inl"
#include "M11SkipTest.inl"
#include "M11ScoreTest.inl"
#include "M10ArenaTest.inl"
#include "M10DialogueTest.inl"
#include "M10InterfaceTest.inl"

static bool CheckPausedReboardJK3MP( ) {
	int reboardAfter = 11000;
	int inactive	 = 0;
	mpMatchShiftOptionalDeadline( reboardAfter, 2500 );
	mpMatchShiftOptionalDeadline( inactive, 2500 );
	return inactive == 0 && jkx::ReboardBlockedJK3( false, false, 12650, reboardAfter ) &&
		   jkx::ReboardBlockedJK3( false, false, 13499, reboardAfter ) &&
		   !jkx::ReboardBlockedJK3( false, false, 13500, reboardAfter );
}

int main( ) {
	if ( !CheckArenaGaitRate( ) ) {
		return 1;
	}
	if ( !CheckPausedReboardJK3MP( ) ) {
		return 1;
	}
	if ( !CheckSnapshotOwnerMP( ) ) {
		return 1;
	}
	if ( !CheckAdmissionMP( ) || !CheckUserInfoMP( ) || !CheckClientInfoLogJK3MP( ) || !CheckR0Admission( ) ) {
		return 1;
	}
	if ( !CheckCommandRandomMP( ) || !CheckSaberChains( ) || !CheckHiltAttackNames( ) ) {
		return 1;
	}
#include "ForceTargetSPTest.inl"
#include "G3PauseTest.inl"
#include "SpeedF4Test.inl"
#include "F5DrainTest.inl"
#include "ThrowObjectTest.inl"
#include "ArenaDeployableTest.inl"
#include "CampaignEquipmentTest.inl"
#include "NPCChargeTest.inl"
	{
		jkx::jetpack_t pack;
		pack.Toggle( 5, false, false );
		if ( !( !pack.active ) ) {
			return 1;
		}
		pack.carried = true;
		pack.fuel	 = 4;
		pack.Toggle( 5, false, false );
		if ( !( !pack.active && !pack.toggle ) ) {
			return 1;
		}
		pack.Update( 6, false, true );
		pack.Toggle( 10, true, false );
		if ( !( !pack.active && pack.toggle == 1010 ) ) {
			return 1;
		}
		pack.Toggle( 1010, false, false );
		if ( !( !pack.active ) ) {
			return 1;
		}
		pack.Toggle( 1011, false, false );
		pack.Update( 1012, true, true );
		pack.Update( 1212, true, true );
		if ( !( pack.active && pack.fuel == 3 && pack.started == 1011 ) ) {
			return 1;
		}
		pack.Update( 1213, false, true );
		pack.Update( 1414, true, true );
		if ( !( !pack.active && !pack.fuel ) ) {
			return 1;
		}
		pack.Update( 1415, false, true );
		if ( !( pack.fuel == 1 ) ) {
			return 1;
		}
		if ( !( !strcmp( jkx::JetpackPoseJK3MP( -1, 1 ), "BOTH_INAIRRIGHT1" ) ) ) {
			return 1;
		}
	}
	static_assert( jkx::JetpackGravityJK3MP( 127 ) == 0.1f && jkx::JetpackGravityJK3MP( 128 ) == 0.25f );
	static_assert( jkx::JetpackVelocityJK3MP( 0, 900, true ) == 12 && jkx::JetpackVelocityJK3MP( 8, 768, true ) == 8 );
	static_assert( jkx::JetpackVelocityJK3MP( -140, 63, false ) == -98 &&
				   jkx::JetpackVelocityJK3MP( -140, 64, false ) == -100 );
	static_assert( jkx::JetpackVelocityJK3MP( 255, 64, true ) == 266 &&
				   jkx::JetpackVelocityJK3MP( 256, 64, true ) == 256 );
	if ( !jkx::ImmuneToGasJK3( false, false, "" ) || !jkx::ImmuneToGasJK3( true, true, "jedi" ) ||
		 !jkx::ImmuneToGasJK3( true, false, "hazard_trooper" ) || !jkx::ImmuneToGasJK3( true, false, "sentry" ) ||
		 jkx::ImmuneToGasJK3( true, false, "noghri" ) || jkx::ImmuneToGasJK3( true, false, "player" ) ) {
		return 1;
	}
	if ( !CheckSiegeAmmo( ) ) {
		return 1;
	}
	if ( !CheckClientIdle( ) || !CheckWeaponAttackClipsJK3MP( ) || !CheckNPCClocksJK3MP( ) ) {
		return 1;
	}
	if ( !CheckAcademyTaunts( ) ) {
		return 1;
	}
	if ( !CheckRemoteSaber( ) ) {
		return 1;
	}

	struct jediSpawnTimers_t {
		int count	= 0;
		int roam	= 9000;
		int grip	= 9000;
		int drain	= 9000;
		int special = 9000;

		void SetInt( const char *key, int value ) {
			++count;
			if ( !std::strcmp( key, "roamTime" ) ) {
				roam = value;
			} else if ( !std::strcmp( key, "gripping" ) ) {
				grip = value;
			} else if ( !std::strcmp( key, "draining" ) ) {
				drain = value;
			} else if ( !std::strcmp( key, "specialEvasion" ) ) {
				special = value;
			}
		}
	};

	const jkx::gameVariant_t variants[] = { jkx::gameVariant_t::JK2SP, jkx::gameVariant_t::JK2MP,
											jkx::gameVariant_t::JK3SP, jkx::gameVariant_t::JK3MP };
	for ( jkx::gameVariant_t variant : variants ) {
		jediSpawnTimers_t initial;
		jkx::JediClearTimers( initial, variant, 500 );
		const bool arena	= variant == jkx::gameVariant_t::JK2MP;
		const bool academy	= variant == jkx::gameVariant_t::JK3SP || variant == jkx::gameVariant_t::JK3MP;
		const bool campaign = variant == jkx::gameVariant_t::JK3SP;
		if ( initial.count != ( arena	   ? 0
								: campaign ? 24
								: academy  ? 23
										   : 21 ) ||
			 initial.roam != ( arena ? 9000 : 500 ) || initial.grip != ( academy ? 500 : 9000 ) ||
			 initial.drain != initial.grip || initial.special != ( campaign ? 500 : 9000 ) ) {
			return 1;
		}
	}
	timerFixture_t roam = { true, 500 };

	struct roamDraw_t {
		int calls = 0;

		int operator( )( int bound ) {
			++calls;
			return bound - 1;
		}
	} draw;

	if ( jkx::JediRefreshRoam( roam, 500, draw ) || draw.calls || !jkx::JediRefreshRoam( roam, 501, draw ) ||
		 draw.calls != 1 || roam.deadline != 5501 ) {
		return 1;
	}
	timerFixture_t timer = { false, 0 };
	if ( !jkx::TimerDone( timer, "attacking", 0 ) || jkx::TimerDone2( timer, "attacking", 1, true ) ) {
		return 1;
	}
	timer.present = true;
	if ( jkx::TimerDone( timer, "attacking", 0 ) || jkx::TimerDone2( timer, "attacking", 0, true ) || !timer.present ) {
		return 1;
	}
	timer.deadline = 500;
	if ( jkx::TimerDone( timer, "attacking", 499 ) || jkx::TimerDone( timer, "attacking", 500 ) ||
		 !jkx::TimerDone( timer, "attacking", 501 ) || !jkx::TimerDone2( timer, "attacking", 501, false ) ||
		 !timer.present || !jkx::TimerDone2( timer, "attacking", 501, true ) || timer.present ||
		 jkx::TimerDone2( timer, "attacking", 502, true ) ) {
		return 1;
	}
	if ( !jkx::TimerStart( timer, "saberDuckUntil", 200, 300 ) ||
		 jkx::TimerStart( timer, "saberDuckUntil", 499, 900 ) || jkx::TimerStart( timer, "saberDuckUntil", 500, 900 ) ||
		 timer.deadline != 500 || !jkx::TimerStart( timer, "saberDuckUntil", 501, 0 ) || timer.deadline != 501 ||
		 jkx::TimerDone( timer, "saberDuckUntil", 501 ) || !jkx::TimerDone( timer, "saberDuckUntil", 502 ) ) {
		return 1;
	}
	deathTimerFixture_t deathTimers = { true, true, true };
	const char *const	names[]		= { "saberDuckUntil", "flee" };
	jkx::TimerClear( deathTimers, names );
	if ( deathTimers.duck || deathTimers.flee || !deathTimers.unrelated ) {
		return 1;
	}
	if ( !jkx::JediHasOffhandJK3( 6, 8, true, true ) || jkx::JediHasOffhandJK3( 7, 1, true, true ) ||
		 jkx::JediHasOffhandJK3( 6, 8, false, true ) || jkx::JediHasOffhandJK3( 6, 8, true, false ) ||
		 jkx::JediHasOffhandJK3( 2, 8, true, true ) ) {
		return 1;
	}
	if ( !jkx::JediWallReleaseJK3( -1, -8, 401, 401 ) || !jkx::JediWallReleaseJK3( 1, 8, 401, 401 ) ||
		 jkx::JediWallReleaseJK3( 1, -8, 500, 500 ) || jkx::JediWallReleaseJK3( 1, 8, 400, 500 ) ||
		 jkx::JediWallReleaseJK3( -1, -8, 500, 400 ) ) {
		return 1;
	}
	if ( !jkx::DestroyerCommitJK3( 32.9f, 100, 100 ) || jkx::DestroyerCommitJK3( 33, 100, 100 ) ||
		 jkx::DestroyerCommitJK3( 0, 99, 100 ) ) {
		return 1;
	}
	if ( jkx::JediSaberStyleJK3( 6, 1, 64, 0 ) != 6 || jkx::JediSaberStyleJK3( 7, 6, 128, 0 ) != 7 ||
		 jkx::JediSaberStyleJK3( 2, 3, 14, 0 ) != 3 || jkx::JediSaberStyleJK3( 2, 3, 14, 1 ) != 1 ) {
		return 1;
	}
	if ( jkx::KothosOrder( 1, true, true, 65536, true, 0 ) != jkx::twinOrder_t::HEAL ||
		 jkx::KothosOrder( 1, true, true, 65537, true, 0 ) != jkx::twinOrder_t::FOLLOW ||
		 jkx::KothosOrder( 0, true, true, 0, false, 0 ) != jkx::twinOrder_t::FOLLOW ||
		 jkx::KothosOrder( 1, true, false, 0, true, 191 * 191 ) != jkx::twinOrder_t::RETREAT ||
		 jkx::KothosOrder( 0, false, true, 0, true, 128 * 128 ) != jkx::twinOrder_t::HOLD ||
		 jkx::KothosOrder( 2, false, true, 0, true, 255 * 255 ) != jkx::twinOrder_t::RETREAT ||
		 jkx::KothosOrder( 2, false, true, 513 * 513, true, 257 * 257 ) != jkx::twinOrder_t::FOLLOW ) {
		return 1;
	}
	if ( !jkx::KyleGrabRange( 10000, -8, 72 ) || jkx::KyleGrabRange( 10001, 0, 0 ) || jkx::KyleGrabRange( 900, 9, 0 ) ||
		 jkx::KyleGrabRange( 900, 0, 73 ) ) {
		return 1;
	}
	if ( jkx::JediPowerScaleJK3( jk2::RANK_ENSIGN, 2, true, true, false ) != 4 ||
		 jkx::JediPowerScaleJK3( jk2::RANK_LT_JG, 1, false, true, true ) != 6 ||
		 jkx::JediPowerScaleJK3( jk2::RANK_ENSIGN, 1, false, false, false ) != 2 ||
		 !jkx::JediGripFacingJK3( -20, 30 ) || jkx::JediGripFacingJK3( 21, 0 ) || jkx::JediGripFacingJK3( 0, -31 ) ) {
		return 1;
	}
	if ( jkx::JediRateNewEnemy( 200, 3, false, true, 65535.0f ) != 7 ||
		 jkx::JediRateNewEnemy( 200, 3, false, true, 65536.0f ) != 2 ||
		 jkx::JediRateNewEnemy( 100, 3, true, false, 0.0f ) != 5 ||
		 jkx::JediRateNewEnemy( 100, 3, false, false, 0.0f ) != 5 || !jkx::JediDeactivateAfterErosion( 5, true ) ||
		 jkx::JediDeactivateAfterErosion( 6, true ) || !jkx::JediDeactivateAfterErosion( 3, false ) ||
		 jkx::JediDeactivateAfterErosion( 4, false ) ) {
		return 1;
	}
	if ( jkx::JediClampAggression( 0, true, true ) != 1 || jkx::JediClampAggression( 12, true, false ) != 7 ||
		 jkx::JediClampAggression( 0, false, false ) != 3 || jkx::JediClampAggression( 12, false, false ) != 10 ||
		 jkx::JediClampAggression( 3, false, true ) != 5 || jkx::JediClampAggression( 21, false, true ) != 20 ) {
		return 1;
	}
	int forward = -127;
	if ( jkx::SpecialSaberInput( jkx::LS_A_T2B, 100, 1000, 120, forward ) ||
		 jkx::SpecialSaberInput( jkx::LS_A_BACK, 100, 1000, 100, forward ) || forward != -127 ||
		 !jkx::SpecialSaberInput( jkx::LS_A_BACK_CR, 100, 1000, 101, forward ) || forward ||
		 !jkx::SpecialSaberInput( jkx::LS_A_LUNGE, 100, 1000, 499, forward ) || forward != 127 ||
		 !jkx::SpecialSaberInput( jkx::LS_A_LUNGE, 100, 1000, 500, forward ) || forward ||
		 jkx::SpecialSaberInput( jkx::LS_A_LUNGE, 100, 1000, 1000, forward ) ) {
		return 1;
	}
	int							   replayIdle = 0;
	int							   replayHit  = 0;
	int							   replayBlock = 0;
	const jkx::saberTraceCommand_t miss		   = { 100, jkx::LS_READY, 2, jkx::saberContact_t::MISS };
	const jkx::saberTraceCommand_t guard	   = { 164, jkx::LS_A_T2B, 2, jkx::saberContact_t::BODY_PARRY };
	miss.Replay( replayIdle, replayHit, replayBlock, 2 );
	const int fullTrace = guard.Replay( replayIdle, replayHit, replayBlock, 2 );
	if ( fullTrace != 60 || replayIdle != 300 || replayHit != 464 || replayBlock != 314 ) {
		return 1;
	}
	replayHit = 200;
	replayBlock = 91;
	const int suppressed = guard.Replay( replayIdle, replayHit, replayBlock, 2 );
	if ( suppressed != 0 || replayHit != 200 || replayBlock != 91 ) {
		return 1;
	}
	replayIdle = 0;
	const int idleTrace = guard.Replay( replayIdle, replayHit, replayBlock, 2 );
	if ( idleTrace != 5 || replayHit != 464 || replayBlock != 91 || replayIdle != 364 ) {
		return 1;
	}
	const jkx::saberTraceCommand_t clash = { 420, jkx::LS_READY, 2, jkx::saberContact_t::CLASH };
	clash.Replay( replayIdle, replayHit, replayBlock, 1 );
	if ( replayBlock != 670 || replayHit != 720 || jkx::SaberRecoil( jkx::saberContact_t::CLASH, 100, 3 ) ||
		 !jkx::SaberRecoil( jkx::saberContact_t::BODY_PARRY, 100, 3 ) ) {
		return 1;
	}
	int idleWound = 0;
	const int hit		= jkx::SaberWoundUntil( 100, false );
	const int block		= jkx::SaberWoundUntil( 100, true );
	if ( hit != 200 || block != 400 || jkx::SaberBlockUntil( 100, 1 ) != 350 || jkx::SaberBlockUntil( 100, 3 ) != 150 ||
		 jkx::SaberTraceDamage( jkx::LS_A_T2B, 2, 200, hit, idleWound ) != 5 ||
		 jkx::SaberTraceDamage( jkx::LS_A_T2B, 2, 201, hit, idleWound ) != 60 ||
		 jkx::SaberTraceDamage( jkx::LS_A_T2B, 2, 400, block, idleWound ) != 0 ||
		 jkx::SaberTraceDamage( jkx::LS_A_FLIP_SLASH, 3, 401, block, idleWound ) != 100 ||
		 jkx::SaberTraceDamage( jkx::LS_READY, 3, 401, block, idleWound ) != 5 ||
		 jkx::SaberTraceDamage( jkx::LS_A_TL2BR, 1, 402, hit, idleWound ) != 35 ||
		 jkx::SaberBodyDamage( jkx::LS_A_JUMP_T__B_, 100, false ) != 140 ||
		 jkx::SaberBodyDamage( jkx::LS_A_BACKSTAB, 35, false ) != 55 ||
		 jkx::SaberBodyDamage( jkx::LS_A_LUNGE, 35, true ) != 52 ||
		 jkx::SaberBodyDamage( jkx::LS_READY, 5, true ) != 5 ) {
		return 1;
	}
	idleWound = 0;
	if ( !jkx::SaberIdleTraceDue( 16, idleWound ) || jkx::SaberIdleTraceDue( 216, idleWound ) ||
		 !jkx::SaberIdleTraceDue( 217, idleWound ) || idleWound != 417 ) {
		return 1;
	}
	for ( int strength = 1; strength <= 3; ++strength ) {
		for ( int defense = 1; defense <= 3; ++defense ) {
			int accepted = 0;
			int draws	 = 0;
			for ( int first = 1; first <= 10; ++first ) {
				for ( int second = 1; second <= 10; ++second ) {
					int calls = 0;
					if ( jkx::SaberDefenseCheck( strength, defense, [ & ]( int ) {
							 ++draws;
							 return ++calls == 1 ? first : second;
						 } ) ) {
						++accepted;
					}
				}
			}
			const int blocks[ 3 ][ 3 ] = { { 100, 100, 100 }, { 80, 92, 100 }, { 0, 0, 80 } };
			const int rolls[ 3 ][ 3 ]  = { { 0, 0, 0 }, { 100, 120, 100 }, { 0, 0, 100 } };
			if ( accepted != blocks[ strength - 1 ][ defense - 1 ] || draws != rolls[ strength - 1 ][ defense - 1 ] ) {
				return 1;
			}
		}
	}
	if ( jkx::SaberLockTrace( 5, false, 60 ) || !jkx::SaberLockTrace( 60, true, 5 ) ||
		 !jkx::SaberLockTrace( 60, false, 60 ) || jkx::SaberLockTrace( 60, true, 60 ) ) {
		return 1;
	}
	// Direct clash, then a body parry at equal, +1 and +2 offense.
	for ( int scenario = 0; scenario < 4; ++scenario ) {
		int accepted = 0;
		int draws	 = 0;
		for ( int first = 1; first <= 10; ++first ) {
			for ( int second = 1; second <= 10; ++second ) {
				int calls = 0;
				if ( jkx::SaberLockChance( scenario != 0, 1, scenario, [ & ]( int bound ) {
						 draws += bound == 10 ? 1 : 1000;
						 return ++calls == 1 ? first : second;
					 } ) ) {
					++accepted;
				}
			}
		}
		const int locks[ 4 ] = { 80, 20, 20, 84 };
		if ( accepted != locks[ scenario ] || draws != ( scenario == 3 ? 120 : 100 ) ) {
			return 1;
		}
	}
	if ( jkx::DuelLoss( jkx::LOCK_BF1 ) != 5 || jkx::DuelLoss( jkx::LOCK_BF2 ) != 5 ||
		 jkx::DuelLoss( jkx::LOCK_CW ) != 6 || jkx::DuelLoss( jkx::LOCK_CCW ) != 7 ) {
		return 1;
	}
	if ( jkx::DuelLockLead( jkx::LS_A_R2L, jkx::LS_A_T2B ) != jkx::LS_A_T2B ||
		 jkx::DuelLockOpponent( jkx::LS_A_R2L, jkx::LS_READY, false ) ||
		 !jkx::DuelLockOpponent( jkx::LS_A_R2L, jkx::LS_PARRY_UL, false ) ||
		 !jkx::DuelLockOpponent( jkx::LS_A_L2R, jkx::LS_READY, true ) ) {
		return 1;
	}
	static_assert( jkx::GripDuration( 1 ) == 5000 && jkx::GripDuration( 2 ) == 4000 && jkx::GripDuration( 3 ) == 4000 );
	static_assert( jkx::KeepGrip( true, 1, 256, 1, true ) && !jkx::KeepGrip( true, 1, 96, 1, false ) &&
				   !jkx::KeepGrip( true, 2, 96, 0.9f, true ) && !jkx::KeepGrip( true, 2, 96, 1, false ) &&
				   !jkx::KeepGrip( true, 3, 96, 1, false ) && !jkx::KeepGrip( true, 3, 256, -1, false ) &&
				   jkx::KeepGrip( true, 3, 256, -1, true ) && !jkx::KeepGrip( true, 3, 257, 1, true ) );
	static_assert( jkx::KeepGrip( false, 1, 256, 1, true ) && !jkx::KeepGrip( false, 2, 128, 1, false ) &&
				   !jkx::KeepGrip( false, 2, 96, 0.5f, true ) && jkx::KeepGrip( false, 3, 256, -1, false ) &&
				   !jkx::KeepGrip( false, 3, 257, 1, true ) );
	static_assert( jkx::GripSqueeze( 1, 4000, false ) == 0 && jkx::GripSqueeze( 2, 3000, false ) == 0 &&
				   jkx::GripSqueeze( 2, 3001, false ) == 20 && jkx::GripSqueeze( 3, 3001, false ) == 40 &&
				   jkx::GripSqueeze( 3, 3002, true ) == 0 );
	static_assert( jkx::GripTransportSpeed( 15 ) == 8 && jkx::GripTransportSpeed( 16 ) == 128 &&
				   jkx::GripTransportSpeed( 64 ) == 256 && jkx::GripTransportSpeed( 128 ) == 512 &&
				   jkx::GripTransportSpeed( 200 ) == 700 );
	static_assert( jkx::ElectrifyTime( 100, 0 ) == 900 );
	static_assert( jkx::ElectrifyTime( 100, 900 ) == 900 );
	static_assert( jkx::ElectrifyTime( 500, 900 ) == 900 );
	static_assert( jkx::ElectrifyTime( 501, 900 ) == 1301 );
	static_assert( !jkx::LightningProjectileTarget( true, false ) );
	static_assert( jkx::LightningProjectileTarget( false, false ) );
	static_assert( jkx::LightningProjectileTarget( true, true ) );
	static_assert( jkx::LightningProjectileTarget( false, true ) );
	static_assert( jkx::ForceLightningCheck2Handed( false, false, false, false ) );
	static_assert( jkx::ForceLightningCheck2Handed( true, true, false, false ) );
	static_assert( jkx::ForceLightningCheck2Handed( true, false, true, false ) );
	static_assert( !jkx::ForceLightningCheck2Handed( true, false, true, true ) );
	static_assert( !jkx::ForceLightningCheck2Handed( true, false, false, false ) );
	static_assert( jkx::TwoHandedLightningSP( true, 3, true ) );
	static_assert( !jkx::TwoHandedLightningSP( false, 3, true ) );
	static_assert( !jkx::TwoHandedLightningSP( true, 2, true ) );
	static_assert( !jkx::TwoHandedLightningSP( true, 3, false ) );
	static_assert( !jkx::HoldLightningSP( true, 1, true, false ) );
	static_assert( !jkx::HoldLightningSP( false, 3, true, false ) );
	static_assert( jkx::HoldLightningSP( true, 2, true, false ) );
	static_assert( !jkx::HoldLightningSP( true, 3, true, true ) );
	static_assert( !jkx::HoldLightningSP( false, 3, false, true ) );
	static_assert( jkx::HoldLightningSP( false, 3, false, false ) );
	static_assert( jkx::LightningTarget( 299, 0.5f, jkx::lightningRadiusMP ) );
	static_assert( !jkx::LightningTarget( 300, 1, jkx::lightningRadiusMP ) );
	static_assert( !jkx::LightningTarget( 0, 0.49f, jkx::lightningRadiusMP ) );
	static_assert( jkx::LightningTarget( 300, 1, jkx::lightningRadiusSP ) );
	static_assert( jkx::LightningTarget( 511, 0.5f, jkx::lightningRadiusSP ) );
	static_assert( !jkx::LightningTarget( 512, 1, jkx::lightningRadiusSP ) );
	static_assert( !jkx::LightningTarget( 0, 0.49f, jkx::lightningRadiusSP ) );
	for ( int rank = 1; rank <= 3; ++rank ) {
		int energy = 100;
		int until  = 0;
		int ready  = 0;
		const int healing[] = { 0, 10, 25, 50 };
		const int academyCost[] = { 0, 65, 60, 50 };
		const int academyHeal[] = { 0, 5, 10, 25 };
		for ( int title = 0; title < 2; ++title ) {
			const bool academy = title == 1;
			const int  cost	   = academy ? academyCost[ rank ] : 25;
			int		   reserve = cost - 1;
			if ( jkx::ForceHeal( academy, rank, 1, 100, reserve ) || reserve != cost - 1 ) {
				return 1;
			}
			reserve = cost;
			if ( jkx::ForceHeal( academy, 0, 1, 100, reserve ) || jkx::ForceHeal( academy, 4, 1, 100, reserve ) ||
				 jkx::ForceHeal( academy, rank, 100, 100, reserve ) ||
				 jkx::ForceHeal( academy, rank, 0, 100, reserve ) || reserve != cost ||
				 jkx::ForceHeal( academy, rank, 1, 100, reserve ) !=
					 ( academy ? academyHeal[ rank ] : healing[ rank ] ) ||
				 reserve ) {
				return 1;
			}
			reserve = cost + 1;
			if ( jkx::ForceHeal( academy, rank, 149, 150, reserve ) != 1 || reserve != 1 ) {
				return 1;
			}
		}
		if ( jkx::ForceHeal( false, rank, 100, 100, energy ) || jkx::ForceHeal( false, rank, 0, 100, energy ) ||
			 energy != 100 || jkx::ForceHeal( false, rank, 1, 100, energy ) != healing[ rank ] ||
			 jkx::ForceHeal( false, rank, 99, 100, energy ) != 1 || energy != 50 ) {
			return 1;
		}
		float scale = 1.0f;
		if ( !jkx::ForceSpeed( rank, 100, energy, until, ready, scale ) || energy || scale != 2.0f ||
			 until != 100 + ( rank + 1 ) * 5000 || ready != 1600 || jkx::SpeedActive( 0, 0 ) ||
			 !jkx::SpeedActive( until, until ) || jkx::SpeedActive( until + 1, until ) ||
			 jkx::ForceSpeed( rank, 1600, energy, until, ready, scale ) ||
			 !jkx::ForceSpeed( rank, 1601, energy, until, ready, scale ) || until ||
			 jkx::ForceSpeed( rank, 1602, energy, until, ready, scale ) ||
			 jkx::ForceHeal( false, rank, 50, 100, energy ) ) {
			return 1;
		}
		energy = 100;
		ready  = 0;
		if ( jkx::RunLightning( rank, true, true, 100, energy, until, ready ) || energy != 100 ||
			 !jkx::RunLightning( rank, true, false, 100, energy, until, ready ) || energy != 98 ||
			 !jkx::RunLightning( rank, true, false, 500, energy, until, ready ) || energy != 97 ||
			 until != ( rank == 1 ? 600 : 1000 ) ) {
			return 1;
		}
		const int stop = rank == 1 ? until + 1 : 501;
		if ( jkx::RunLightning( rank, false, false, stop, energy, until, ready ) || until ||
			 ready != stop + ( rank == 1 ? 3000 : 1500 ) ||
			 jkx::RunLightning( rank, true, false, ready - 1, energy, until, ready ) || energy != 97 ) {
			return 1;
		}
		energy = 25;
		if ( jkx::RunLightning( rank, true, false, ready, energy, until, ready ) || energy != 24 || until ) {
			return 1;
		}
	}
	jkx::rejectedInput_t spawnPress;
	spawnPress.RestoreAttack( true, true );
	spawnPress.Update( true, spawnPress.SpawnHeld( true ) );
	if ( !spawnPress.SpawnHeld( true ) || spawnPress.jump ) {
		return 1;
	}
	// Releasing fire frees a still-held jump. Replay of a pre-release
	// snapshot must apply the original restriction again.
	spawnPress.Update( true, false );
	if ( spawnPress.SpawnHeld( true ) ) {
		return 1;
	}
	spawnPress.RestoreAttack( true, false );
	if ( !spawnPress.SpawnHeld( true ) || spawnPress.SpawnHeld( false ) ) {
		return 1;
	}
	spawnPress.RestoreAttack( false, false );
	spawnPress.RestoreAttack( true, false );
	if ( spawnPress.SpawnHeld( true ) || !spawnPress.attack ) {
		return 1;
	}
	jkx::rejectedInput_t veto = { true, true };
	veto.Update( true, true );
	if ( !veto.jump || !veto.attack ) {
		return 1;
	}
	veto.Update( true, false );
	veto.Update( true, true );
	if ( !veto.jump || veto.attack ) {
		return 1;
	}
	veto.Update( false, true );
	veto.Update( true, true );
	if ( veto.jump || veto.attack ) {
		return 1;
	}
	bool lastImpulseBit = false;
	if ( jkx::ConsumeImpulseEdge( false, true, lastImpulseBit ) ||
		 !jkx::ConsumeImpulseEdge( true, true, lastImpulseBit ) ||
		 jkx::ConsumeImpulseEdge( false, false, lastImpulseBit ) ||
		 jkx::ConsumeImpulseEdge( true, true, lastImpulseBit ) ||
		 !jkx::ConsumeImpulseEdge( true, false, lastImpulseBit ) ) {
		return 1;
	}
	bool held = true;
	int	 hits = 0;
	for ( int i = 1; i <= 3; ++i ) {
		if ( jkx::SaberLockPressure( true, held, hits, 3 ) != -1 ||
			 jkx::SaberLockPressure( false, held, hits, 3 ) != -1 ||
			 jkx::SaberLockPressure( true, held, hits, 3 ) != ( i == 3 ? 4 : -1 ) || hits != i % 3 ) {
			return 1;
		}
	}
	static_assert( jkx::LockTapTime( 37296, 16, 1, 0 ) == 37312 );
	static_assert( jkx::LockTapTime( 37296, 16, 0, 1 ) == 37296 );
	const int taps[] = { 36992, 37152, 37312 };
	if ( jkx::PredictLockBreak( jkx::LOCK_CCW, 30, 3, 0, 3, taps, 3, 37312, 42656, 36976, 16, 0, 0 ) != 37312 ||
		 jkx::PredictLockBreak( jkx::LOCK_CCW, 30, 3, 2, 3, taps + 2, 1, 37311, 42656, 36976, 16, 0, 0 ) ||
		 jkx::PredictLockBreak( jkx::LOCK_CW, 30, 27, 2, 3, taps + 2, 1, 37312, 42656, 36976, 16, 0, 0 ) != 37312 ||
		 jkx::PredictLockBreak( jkx::LOCK_CCW, 30, 3, 2, 3, taps + 2, 1, 37312, 37312, 36976, 16, 0, 0 ) ||
		 jkx::PredictLockBreak( jkx::LOCK_CCW, 30, 7, 2, 3, taps + 2, 1, 37312, 42656, 36976, 16, 0, 0 ) ) {
		return 1;
	}
	// Push pressure is consumed on consecutive ticks. A snapshot taken
	// between advances already contains the outstanding three hits.
	if ( jkx::PredictLockBreak( jkx::LOCK_CCW, 30, 8, 0, 3, NULL, 0, 37312, 42656, 37280, 16, 37296, 6 ) != 37312 ||
		 jkx::PredictLockBreak( jkx::LOCK_CW, 30, 26, 3, 3, NULL, 0, 37312, 42656, 37296, 16, 0, 0 ) != 37312 ||
		 jkx::PredictLockBreak( jkx::LOCK_CCW, 30, 8, 0, 3, NULL, 0, 37296, 42656, 37280, 16, 37296, 6 ) ||
		 jkx::PredictLockBreak( jkx::LOCK_CCW, 30, 8, 0, 3, NULL, 0, 37312, 42656, 37296, 16, 37296, 6 ) ) {
		return 1;
	}
	// Six rank-three Push hits consume two advances without another attack edge.
	hits = 6;
	if ( jkx::SaberLockPressure( true, held, hits, 3 ) != 4 || jkx::SaberLockPressure( true, held, hits, 3 ) != 4 ||
		 jkx::SaberLockPressure( true, held, hits, 3 ) != -1 || hits != 0 ) {
		return 1;
	}
	static_assert( jkx::SaberLockDistance( 64 ) && jkx::SaberLockDistance( 6400 ) && !jkx::SaberLockDistance( 63 ) &&
				   !jkx::SaberLockDistance( 6401 ) );
	if ( !CheckSaberThrow( ) ) {
		return 1;
	}
	jkx::saberStyle_t style;
	style.Cycle( 3, true );
	if ( style.DrawLevel( ) != 3 || style.saberAnimLevel != 2 ) {
		return 1;
	}
	style.Cycle( 3, true );
	style.Update( true );
	if ( style.DrawLevel( ) != 1 || style.saberAnimLevel != 2 ) {
		return 1;
	}
	style.UpdateAfterDeath( true, false );
	style.UpdateAfterDeath( false, true );
	if ( style.saberAnimLevel != 2 || style.saberCycleQueue != 1 ) {
		return 1;
	}
	style.UpdateAfterDeath( false, false );
	if ( style.saberAnimLevel != 1 || style.saberCycleQueue ) {
		return 1;
	}
	style.Cycle( 3, true );
	style.Update( false );
	if ( style.saberAnimLevel != 2 || style.saberCycleQueue ) {
		return 1;
	}
	style.Cycle( 1, false );
	if ( style.saberAnimLevel != 1 || style.saberCycleQueue ) {
		return 1;
	}
	using jkx::jumpMove_t;
	for ( int i = 0; i < 3; ++i ) {
		using jkx::handExtend_t;
		handExtend_t	   hand		   = i == 0 ? handExtend_t::Knockdown : handExtend_t::QuickKnockdown;
		const int		   durations[] = { 1000, 600, 800 };
		const int		   speeds[]	   = { 0, 200, 300 };
		const handExtend_t poses[]	   = { handExtend_t::Getup, handExtend_t::QuickGetup, handExtend_t::ForceGetup };
		int				   until	   = 1100;
		if ( jkx::UpdateKnockdown( hand, until, 1100, 127, 2 ) || until != 1100 ||
			 jkx::UpdateKnockdown( hand, until, 1104,
								   i == 0	? 127
								   : i == 1 ? 0
											: -127,
								   i ? 2 : 1 ) != speeds[ i ] ||
			 hand != poses[ i ] || until != 1104 + durations[ i ] ||
			 jkx::UpdateKnockdown( hand, until, until, 127, 2 ) || hand != poses[ i ] ||
			 jkx::UpdateKnockdown( hand, until, until + 1, 127, 2 ) || until || hand != handExtend_t::None ) {
			return 1;
		}
	}
	{
		const char *left  = jkx::RollGetupClipMP( jkx::SpecialRollGetupMP( 0, -127 ), true );
		const char *right = jkx::RollGetupClipMP( jkx::SpecialRollGetupMP( 0, 127 ), true );
		const char *front = jkx::RollGetupClipMP( jkx::SpecialRollGetupMP( 127, 0 ), true );
		const char *back  = jkx::RollGetupClipMP( jkx::SpecialRollGetupMP( -127, 0 ), true );
		if ( !left || !right || !front || !back || jkx::RollGetupCommandMP( left, 100, 1300, 250 ).right != -48 ||
			 jkx::RollGetupCommandMP( right, 100, 1300, 250 ).right != 48 ||
			 jkx::RollGetupCommandMP( front, 1151, 1300, 250 ).forward ||
			 jkx::RollGetupCommandMP( front, 1150, 1300, 250 ).forward != 64 ||
			 jkx::RollGetupCommandMP( front, 550, 1300, 250 ).forward ||
			 jkx::RollGetupCommandMP( back, 950, 1300, 250 ).forward != -64 ||
			 jkx::RollGetupCommandMP( back, 250, 1300, 250 ).forward ||
			 jkx::RollGetupCommandMP( back, 800, 1300, 250 ).speed != 160 ) {
			return 1;
		}
	}
	const jumpMove_t flips[] = { jumpMove_t::WallFlipLeft, jumpMove_t::WallFlipRight, jumpMove_t::WallFlipBack };
	for ( jumpMove_t move : flips ) {
		if ( !jkx::KickFlipContact( jkx::gameVariant_t::JK2MP, move ) ||
			 jkx::KickFlipContact( jkx::gameVariant_t::JK3MP, move ) ||
			 jkx::KickFlipContact( jkx::gameVariant_t::JK2SP, move ) ||
			 jkx::KickFlipContact( jkx::gameVariant_t::JK3SP, move ) ) {
			return 1;
		}
	}
	if ( jkx::KickFlipContact( jkx::gameVariant_t::JK2MP, jumpMove_t::WallRunLeft ) ||
		 jkx::KickFlipContact( jkx::gameVariant_t::JK2MP, jumpMove_t::WallRunRight ) ||
		 jkx::KickFlipContact( jkx::gameVariant_t::JK2MP, jumpMove_t::Backflip ) ) {
		return 1;
	}
	if ( jkx::KickFlipDamage( 419.99f ) != 20 || jkx::KickFlipDamage( 420.0f ) != 21 || !jkx::KickFlipKnockdown( 3 ) ||
		 jkx::KickFlipKnockdown( 4 ) ) {
		return 1;
	}
	if ( jkx::GroundJump( 0, -1, 0, false ) != jumpMove_t::None ||
		 jkx::GroundJump( 1, -1, 0, false ) != jumpMove_t::Backflip ||
		 jkx::GroundJump( 1, -1, 0, true ) != jumpMove_t::None ||
		 jkx::GroundJump( 1, 1, 1, false ) != jumpMove_t::None ||
		 jkx::GroundJump( 2, 1, 1, false ) != jumpMove_t::WallRunRight ||
		 jkx::GroundJump( 2, 0, -1, false ) != jumpMove_t::WallFlipLeft ||
		 jkx::GroundJump( 3, 1, 0, false ) != jumpMove_t::WallFlipBack || jkx::CanDismount( 400, 401 ) ||
		 jkx::CanDismount( 401, 400 ) || !jkx::CanDismount( 401, 401 ) || !jkx::CanDismount( 1850 - 1088, 1088 ) ||
		 jkx::CanDismount( 1850 - 400, 400 ) ) {
		return 1;
	}
	if ( !jkx::StationarySaberLegsJK3MP( "BOTH_STAND2" ) || jkx::StationarySaberLegsJK3MP( "BOTH_FORCELAND1" ) ||
		 jkx::StationarySaberLegsJK3MP( "BOTH_CARTWHEEL_LEFT" ) ||
		 jkx::StationarySaberLegsJK3MP( "BOTH_FLIP_HOLD7" ) ) {
		return 1;
	}
	const bool flipTitles[] = { false, true };
	for ( bool academy : flipTitles ) {
		if ( jkx::BodyBlendMP( "", "BOTH_RUN1", academy, false, true ) != ( academy ? 100 : 150 ) ||
			 jkx::BodyBlendMP( "BOTH_RUN1", "BOTH_FLIP_F", academy, false, true ) != 200 ||
			 jkx::BodyBlendMP( "BOTH_WALL_RUN_LEFT", "BOTH_LAND1", academy, false, true ) != 200 ||
			 jkx::BodyBlendMP( "BOTH_JUMPATTACK6", "BOTH_STAND1", academy, false, true ) != ( academy ? 200 : 150 ) ||
			 jkx::BodyBlendMP( "BOTH_RUN1", "BOTH_FLIP_F", academy, false, false ) != 0 ||
			 jkx::BodyBlendMP( "BOTH_RUN1", "BOTH_FLIP_F", academy, true, false ) != 150 ||
			 jkx::BodyBlendMP( "BOTH_FLIP_B", "BOTH_LAND1", academy, true, true ) != 150 ) {
			return 1;
		}
		const jkx::flipPoseMP_t direct = jkx::FlipPoseMP( "BOTH_FLIP_B", academy );
		const jkx::flipPoseMP_t back   = jkx::FlipPoseMP( "BOTH_FLIP_BACK2", academy );
		const jkx::flipPoseMP_t wall   = jkx::FlipPoseMP( "BOTH_WALL_RUN_LEFT_STOP", academy );
		if ( !direct.flipping || !direct.direct || direct.special || !back.flipping || back.direct || !back.special ||
			 !back.allowRebound || !wall.flipping || wall.special != academy ||
			 jkx::FlipPoseMP( "BOTH_JUMPATTACK6", academy ).flipping != academy ||
			 jkx::FlipPoseMP( "BOTH_ARIAL_RIGHT", academy ).special != academy ||
			 jkx::FlipPoseMP( "BOTH_FORCEWALLRUNFLIP_START", academy ).flipping ||
			 jkx::FlipPoseMP( "BOTH_FORCEWALLRUNFLIP_END", academy ).flipping != academy ||
			 !jkx::FlipPoseMP( "BOTH_FORCEWALLREBOUND_LEFT", academy ).allowRebound ||
			 jkx::JumpForDirection( 1, 1, 0, false, 200, direct.direct ) != jumpMove_t::None ||
			 jkx::JumpForDirection( 2, 1, 0, false, -151, direct.direct ) != jumpMove_t::ForceBack ) {
			return 1;
		}
	}
	if ( jkx::JumpForDirection( 1, -1, 1, true, 200 ) != jumpMove_t::FlipBack ||
		 jkx::JumpForDirection( 1, 0, 0, true, 200 ) != jumpMove_t::None ||
		 jkx::JumpForDirection( 2, 0, 0, true, 150 ) != jumpMove_t::None ||
		 jkx::JumpForDirection( 2, 0, 0, false, -151 ) != jumpMove_t::ForceBack ||
		 jkx::JumpForDirection( 3, 0, 0, true, 151 ) != jumpMove_t::ForceRight ) {
		return 1;
	}
	using jkx::landingMP_t;
	static_assert( jkx::LandingMP( false, jumpMove_t::ForceLeft, false, false, false ) == landingMP_t::None );
	static_assert( jkx::LandingMP( true, jumpMove_t::ForceLeft, false, false, false ) == landingMP_t::Left );
	static_assert( jkx::LandingMP( true, jumpMove_t::ForceRight, true, true, false ) == landingMP_t::Right );
	static_assert( jkx::LandingMP( false, jumpMove_t::ForceRight, true, true, false ) == landingMP_t::Backward );
	static_assert( jkx::LandingMP( true, jumpMove_t::FlipBack, true, false, true ) == landingMP_t::None );
	static_assert( jkx::LandingMP( false, jumpMove_t::None, true, false, false ) == landingMP_t::Forward );
	static_assert( jkx::KickLandingJK3MP( 0 ) == landingMP_t::KickForward );
	static_assert( jkx::KickLandingJK3MP( 1 ) == landingMP_t::KickBack );
	static_assert( jkx::KickLandingJK3MP( 2 ) == landingMP_t::KickRight );
	static_assert( jkx::KickLandingJK3MP( 3 ) == landingMP_t::KickLeft );
	static_assert( jkx::KickLandingJK3MP( 4 ) == landingMP_t::None );
	constexpr jkx::weaponLandingMP_t impact{ 1600 };
	static_assert( !jkx::weaponLandingMP_t{ }.Ready( 0, -1 ) );
	static_assert( impact.Interrupts( 1584 ) && !impact.Interrupts( 1600 ) && !impact.Interrupts( 1616 ) );
	static_assert( impact.Ready( 1600, -1 ) && impact.Ready( 1728, 1600 ) && !impact.Ready( 1744, -1 ) );
	jkx::jumpPoseMP_t drop;
	drop.Airborne( jumpMove_t::None, 0, 0, true, false, true );
	drop.Airborne( jumpMove_t::None, 0, 0, true, true, false );
	if ( !drop.backwards || !drop.BeginLanding( 400, landingMP_t::Backward, 300, false, false ) || !drop.legsOnly ||
		 drop.until != 530 || drop.BeginLanding( 416, landingMP_t::Backward, 300, false, false ) ) {
		return 1;
	}
	drop.Airborne( jumpMove_t::ForceLeft, 600, 500, true, false );
	if ( drop.backwards || drop.landing != landingMP_t::None ||
		 !drop.BeginLanding( 700, landingMP_t::Left, 200, true, false ) || drop.legsOnly || drop.until != 900 ) {
		return 1;
	}
	static_assert( jkx::ExtendingJumpMP( 3, 240, 260, true, 5 ) );
	static_assert( !jkx::ExtendingJumpMP( 3, 384, 260, true, 5 ) );
	static_assert( !jkx::ExtendingJumpMP( 2, 192, 260, true, 5 ) );
	static_assert( !jkx::ExtendingJumpMP( 3, 240, 0, true, 5 ) );
	static_assert( !jkx::ExtendingJumpMP( 3, 240, 260, false, 5 ) );
	static_assert( !jkx::ExtendingJumpMP( 3, 240, 260, true, 0 ) );
	jkx::jumpPoseMP_t ascent;
	ascent.Airborne( jumpMove_t::ForceForward, 100, 850, false, true );
	if ( strcmp( jkx::AirLandClipMP( ascent.move ), "BOTH_FORCELAND1" ) ||
		 strcmp( jkx::AirLandClipMP( jumpMove_t::ForceLeft ), "BOTH_FORCELANDLEFT1" ) ||
		 strcmp( jkx::AirLandClipMP( jumpMove_t::ForceRight ), "BOTH_FORCELANDRIGHT1" ) ||
		 strcmp( jkx::AirLandClipMP( jumpMove_t::ForceBack ), "BOTH_FORCELANDBACK1" ) ||
		 jkx::AirLandClipMP( jumpMove_t::WallFlipBack ) || jkx::AirLandClipMP( jumpMove_t::AerialRight ) ||
		 ascent.BeginAirLand( 949, 700, true, true, true ) || ascent.BeginAirLand( 950, 700, false, true, true ) ||
		 ascent.BeginAirLand( 950, 700, true, false, true ) || !ascent.BeginAirLand( 950, 700, true, true, true ) ) {
		return 1;
	}
	ascent.Airborne( jumpMove_t::ForceForward, 100, 850, false, false );
	if ( !ascent.legsOnly || ascent.airLandStart != 950 || !ascent.Active( 1649 ) || ascent.Active( 1650 ) ||
		 ascent.BeginAirLand( 1650, 700, true, true, false ) ||
		 !ascent.BeginLanding( 1650, landingMP_t::Forward, 250, false, false ) || ascent.airLandStart ) {
		return 1;
	}
	jkx::jumpPoseMP_t jumpPose;
	jumpPose.Airborne( jumpMove_t::WallRunLeft, 100, 1850, false, true );
	jumpPose.Airborne( jumpMove_t::WallRunLeft, 100, 1850, false, false );
	if ( jumpPose.Active( 99 ) || !jumpPose.Land( 900, false ) || !jumpPose.Land( 1029, false ) ||
		 jumpPose.Land( 1030, false ) ) {
		return 1;
	}
	jumpPose.Airborne( jumpMove_t::WallRunRight, 2000, 1850, true, false );
	if ( !jumpPose.Land( 2600, true ) || !jumpPose.Land( 3849, true ) || jumpPose.Land( 3850, true ) ) {
		return 1;
	}
	jumpPose.Airborne( jumpMove_t::DismountRight, 4000, 714, true, true );
	if ( !jumpPose.Land( 4200, true ) || !jumpPose.legsOnly || !jumpPose.Land( 4713, true ) ||
		 jumpPose.Land( 4714, true ) ) {
		return 1;
	}
	jumpPose.Airborne( jumpMove_t::StopRight, 5000, 800, false, true );
	if ( jumpPose.Land( 5100, false ) ) {
		return 1;
	}
	jumpPose.Airborne( jumpMove_t::StopRight, 5000, 800, false, true );
	if ( !jumpPose.Land( 5100, true ) || jumpPose.Land( 5800, true ) ) {
		return 1;
	}
	if ( !CheckWeaponCharge( ) ) {
		std::fprintf( stderr, "JK2MP charge accounting mismatch\n" );
		return 1;
	}
	for ( int rank = 0; rank <= 3; rank++ ) {
		int			power	 = 100;
		int			deadline = 0;
		bool		active	 = false;
		const float speed	 = jkx::ForceJumpVelocity( rank, 33, 180, true, power, active );
		if ( active != ( rank > 0 ) || ( rank == 0 ? speed != 180 : speed <= 225 ) ) {
			return 1;
		}
		if ( rank > 0 ) {
			jkx::DrainJump( rank, speed, 116, power, deadline );
			const int expected = 100 - 20 / rank;
			if ( power != expected || deadline != ( rank == 1 ? 316 : 416 ) ||
				 jkx::ForceJumpVelocity( rank, 60, speed, false, power, active ) != speed ||
				 jkx::ForceJumpVelocity( rank, 60, speed, true, 0, active ) != 225 ) {
				return 1;
			}
			const int due = deadline;
			jkx::DrainJump( rank, speed, due, power, deadline );
			jkx::DrainJump( rank, -1, due + 1, power, deadline );
			if ( power != expected || deadline != due + 1 + ( rank == 1 ? 200 : 300 ) ) {
				return 1;
			}
		}
	}
	static_assert( jkx::ForceJumpZStartMP( false, -24.0f ) == -24.0f );
	static_assert( jkx::ForceJumpZStartMP( true, -24.0f ) == -24.1f );
	static_assert( jkx::ForceJumpZStartMP( true, 0.0f ) == 0.0f );
	static_assert( jkx::ForceJumpZStartMP( true, -23.99f ) == -23.99f );
	static_assert( jkx::LevitationCostMP( 1, 0 ) == 0 && jkx::LevitationCostMP( 1, 50 ) == 4 &&
				   jkx::LevitationCostMP( 1, 100 ) == 6 && jkx::LevitationCostMP( 1, 150 ) == 8 &&
				   jkx::LevitationCostMP( 1, 200 ) == 12 && jkx::LevitationCostMP( 1, 250 ) == 16 &&
				   jkx::LevitationCostMP( 3, 420 ) == 6 && jkx::LevitationCostMP( 3, 336 ) == 6 );
	int reserve = 5;
	jkx::SpendLevitationMP( 3, 336, reserve );
	if ( reserve ) {
		return 1;
	}
	const int nextPacket = jkx::StationDeadline( 500, true );
	const int done		 = jkx::StationDeadline( 500, false );
	if ( jkx::StationReady( 600, nextPacket ) || !jkx::StationReady( 601, nextPacket ) ||
		 jkx::StationReady( 1500, done ) || !jkx::StationReady( 1501, done ) || jkx::StationPacket( 75 ) != 4 ||
		 jkx::StationPacket( 2 ) != 2 || jkx::StationPacket( 75, 1 ) != 1 || jkx::StationPacket( 75, 0 ) != 0 ||
		 jkx::StationPacket( 0 ) != 0 ) {
		std::fprintf( stderr, "Floor station packet or cooldown mismatch\n" );
		return 1;
	}
	if ( !CheckGalakSaberDamage( ) ) {
		std::fprintf( stderr, "Galak shield damage or recharge mismatch\n" );
		return 1;
	}
	using jkx::weapon_t;
	if ( !jk2::CanYieldWeapon( weapon_t::WP_BLASTER, 25, 40, false, true, 65536, true ) ||
		 jk2::CanYieldWeapon( weapon_t::WP_BLASTER, 25, 40, false, true, 65535, true ) ||
		 !jk2::CanYieldWeapon( weapon_t::WP_BLASTER, 25, 40, true, false, 0, false ) ||
		 jk2::CanYieldWeapon( weapon_t::WP_BLASTER, 25, 25, true, true, 65536, true ) ||
		 jk2::CanYieldWeapon( weapon_t::WP_ROCKET_LAUNCHER, 1, 40, true, true, 65536, true ) ||
		 !jk2::CanYieldWeapon( weapon_t::WP_NONE, 40, 40, false, false, 0, false ) ||
		 jk2::SurrenderToOpponent( 2, true, true, false, 0, true, false, false, 0, true ) ||
		 jk2::SurrenderToOpponent( 0, false, true, false, 0, true, false, false, 0, true ) ||
		 !jk2::SurrenderToOpponent( 1, true, true, false, 0, true, false, false, 0, false ) ||
		 jk2::SurrenderToOpponent( 1, true, true, true, 0, false, true, true, 16384, true ) ||
		 !jk2::SurrenderToOpponent( 1, true, false, false, 3, false, false, true, 4095, true ) ||
		 jk2::SurrenderToOpponent( 1, true, false, false, 2, false, false, true, 4095, true ) ||
		 jk2::SurrenderToOpponent( 1, false, false, true, 0, false, true, true, 4096, true ) ) {
		std::fprintf( stderr, "Outcast surrender eligibility changed\n" );
		return 1;
	}
	if ( !jk2::CoverFireRecent( 11000, 1001, 1001 ) || jk2::CoverFireRecent( 11000, 1000, 1001 ) ||
		 jk2::CoverFireRecent( 11000, 1001, 1000 ) || jk2::CoverFireRecent( 100, 0, 100 ) ||
		 !jk2::CoverFireImpact( weapon_t::WP_BLASTER, false, 5000, 16384, 65537 ) ||
		 jk2::CoverFireImpact( weapon_t::WP_BLASTER, false, 5001, 16384, 65537 ) ||
		 jk2::CoverFireImpact( weapon_t::WP_BLASTER, false, 0, 16383, 0 ) ||
		 jk2::CoverFireImpact( weapon_t::WP_REPEATER, true, 0, 65535, 0 ) ||
		 !jk2::CoverFireImpact( weapon_t::WP_REPEATER, false, 0, 65535, 0 ) ||
		 !jk2::CoverFireImpact( weapon_t::WP_ROCKET_LAUNCHER, false, 5001, 65536, 262144 ) ) {
		std::fprintf( stderr, "Outcast covering fire timing or impact distances changed\n" );
		return 1;
	}
	if ( jk2::ForceThrowHold( true, false, 0.5f ) != 200 || jk2::ForceThrowHold( false, false, 0.5f ) != 650 ||
		 jk2::ForceThrowHold( true, true, 0.5f ) != 100 || jk2::ForceThrowHold( false, true, 0.25f ) != 162 ) {
		return 1;
	}
	if ( !CheckLockInput( ) ) {
		return 1;
	}
	if ( !CheckAlertSenses( ) ) {
		std::fprintf( stderr, "Outcast sight/sound alert selection failed\n" );
		return 1;
	}
	const bool shieldPassed	  = TestCampaignVehicleDamage( ) && CheckShieldDamage( 0, 60, 100, 0, 0 ) &&
								CheckShieldDamage( 13, 0, 100, 13, 0 ) && CheckShieldDamage( 13, 51, 100, 0, 13 ) &&
								CheckShieldDamage( 13, 50, 100, 7, 6 ) && CheckShieldDamage( 13, 30, 40, 0, 13 ) &&
								CheckShieldDamage( 100, 60, 100, 40, 60 ) && CheckShieldDamage( 13, 1, 100, 12, 1 ) &&
								CheckShieldDamage( 1, 60, 100, 1, 1 ) && CheckShieldDamage( 1, 1, 100, 1, 1 ) &&
								CheckShieldDamage( 1, 0, 100, 1, 0 );
	const bool dodgePassed	  = !jk2::JediCanDodge( jk2::RANK_CIVILIAN ) && jk2::JediCanDodge( jk2::RANK_CREWMAN ) &&
								!jk2::JediCanDodge( jk2::RANK_ENSIGN ) && jk2::JediCanDodge( jk2::RANK_LT_JG );
	const bool distancePassed =
		jk2::SaberFlightSpeed( 3, true, 1, false, 0 ) == 500 && jk2::SaberFlightSpeed( 3, false, 199, false, 0 ) == 2 &&
		jk2::SaberFlightSpeed( 3, false, 200, false, 0 ) == 500 &&
		jk2::SaberFlightSpeed( 3, false, 16, true, 16 ) == 62 &&
		jk2::SaberFlightSpeed( 3, false, 17, true, 16 ) == 120 &&
		jk2::SaberFlightSpeed( 2, false, 24, false, 0 ) == 78 &&
		jk2::SaberFlightSpeed( 2, false, 25, false, 0 ) == 120 &&
		jk2::SaberFlightSpeed( 2, false, 49, false, 0 ) == 128 &&
		jk2::SaberFlightSpeed( 2, false, 50, false, 0 ) == 500 && jk2::JediThrowDirection( 100, 99.0f ) == 0 &&
		jk2::JediThrowDirection( 101, 99.0f ) == 1 && jk2::JediThrowDirection( 256, 256.0f ) == 0 &&
		jk2::JediThrowDirection( 256, 256.5f ) == -1 && jk2::JediDirection( 64, 9, true, false, true, true ) == 0 &&
		jk2::JediDirection( 63, 9, true, false, true, true ) == -1 &&
		jk2::JediDirection( 50, 3, false, false, true, true ) == -1 &&
		jk2::JediDirection( 65, 6, false, false, true, false ) == 0 &&
		jk2::JediDirection( 65, 6, false, false, false, true ) == 0 &&
		jk2::JediDirection( 65, 6, false, false, true, true ) == 1 &&
		jk2::JediDirection( 256, 2, false, false, true, true ) == 0 &&
		jk2::JediDirection( 257, 2, false, false, true, true ) == 1;
	using jk2::guardSide_t;
	const bool guardsPassed = !jk2::JediSwingApproaches( -1.0f ) && !jk2::JediSwingApproaches( 0.19f ) &&
							  jk2::JediSwingApproaches( 0.2f ) && jk2::JediSwingApproaches( 3.0f ) &&
							  jk2::JediGuardSide( 6, 0, 1 ) == guardSide_t::TOP &&
							  jk2::JediGuardSide( 6, 0, 0 ) == guardSide_t::UPPER_RIGHT &&
							  jk2::JediGuardSide( 6, 0, 0, true ) == guardSide_t::TOP &&
							  jk2::JediGuardSide( -5, -4, 1 ) == guardSide_t::UPPER_LEFT &&
							  jk2::JediGuardSide( -12, 4, 1 ) == guardSide_t::UPPER_RIGHT &&
							  jk2::JediGuardSide( -22, 0, 1 ) == guardSide_t::LOWER_RIGHT &&
							  jk2::JediGuardSide( -22, -1, 1 ) == guardSide_t::LOWER_LEFT;
	using jk2::jediAttack_t;
	IdleDraws  strafe = { { 0, 3 }, { 4, 4 }, 0, true };
	const bool attacksPassed =
		!jk2::JediAttackStrafe( strafe, jediAttack_t::COUNTER, false ) &&
		!jk2::JediAttackStrafe( strafe, jediAttack_t::PRESS_LOCK, false ) &&
		!jk2::JediAttackStrafe( strafe, jediAttack_t::HOLD, false ) &&
		!jk2::JediAttackStrafe( strafe, jediAttack_t::CUT, true ) &&
		jk2::JediAttackStrafe( strafe, jediAttack_t::CUT, false ) &&
		!jk2::JediAttackStrafe( strafe, jediAttack_t::CUT, false ) && strafe.valid && strafe.count == 2 &&
		jk2::JediAttackRequest( true, true, true, true, false, false ) == jediAttack_t::HOLD &&
		jk2::JediAttackRequest( false, true, true, false, true, true ) == jediAttack_t::PRESS_LOCK &&
		jk2::JediAttackRequest( false, false, true, false, true, false ) == jediAttack_t::COUNTER &&
		jk2::JediAttackRequest( false, false, false, true, true, false ) == jediAttack_t::HOLD &&
		jk2::JediAttackRequest( false, false, false, true, false, true ) == jediAttack_t::HOLD &&
		jk2::JediAttackRequest( false, false, false, true, false, false ) == jediAttack_t::CUT;
	const bool weaponsPassed =
		CheckWeaponNumbers( ) && CheckRoamAggression( ) && CheckPursuitSpeech( ) && CheckAttackVoice( ) &&
		CheckBattleTaunts( ) && CheckIdleDecisions( ) && CheckFailedStrafe( ) && CheckPainChance( ) &&
		CheckParryDelays( ) && CheckRankStyles( ) && CheckDuckDecisions( ) && CheckLowEvasion( ) &&
		CheckSpeedResponse( ) && CheckRangedForce( ) && CheckFlipTargets( ) && CheckGroundedSaberRequest( ) &&
		CheckLateralCommands( ) && CheckLateralFlips( ) && CheckButterfly( ) && CheckChannelStart( ) &&
		CheckJumpGuard( ) && CheckWalkButton( ) && CheckGripTicks( ) && CheckJumpClips( ) && CheckJumpFloor( ) &&
		CheckWallFlip( ) && CheckStrongJump( ) && CheckThrowRelease( ) && CheckReflectionAim( );
	const bool lockPressPassed =
		jk2::JediLockPressChance( jk2::RANK_COMMANDER, false, false, false ) == jk2::RANK_COMMANDER &&
		jk2::JediLockPressChance( jk2::RANK_LT_JG, false, false, true ) == 5 &&
		jk2::JediLockPressChance( jk2::RANK_COMMANDER, true, false, false ) == 20 &&
		jk2::JediLockPressChance( jk2::RANK_COMMANDER, false, true, false ) == 10;
	return CheckCampaignStarts( ) && CheckProbeFlight( ) && CheckSquadPointChoices( ) && CheckTrooperSight( ) &&
				   CheckRearAttacks( ) && CheckQuadrantChoices( ) && lockPressPassed && guardsPassed && attacksPassed &&
				   dodgePassed && distancePassed && shieldPassed && weaponsPassed
			   ? 0
			   : 1;
}

static_assert( jkx::MayDeferModelMP( true, false, false, true ) );
static_assert( !jkx::MayDeferModelMP( false, false, false, true ) );
static_assert( !jkx::MayDeferModelMP( true, true, false, true ) );
static_assert( !jkx::MayDeferModelMP( true, false, true, true ) );
static_assert( !jkx::MayDeferModelMP( true, false, false, false ) );
static_assert( !jkx::DeferredBotLoadMP( true, true, "Kyle", 1000 ) );
static_assert( jkx::DeferredBotLoadMP( true, true, "Kyle", 1001 ) );
static_assert( !jkx::DeferredBotLoadMP( false, true, "Kyle", 1001 ) );
static_assert( !jkx::DeferredBotLoadMP( true, false, "Kyle", 1001 ) );
static_assert( !jkx::DeferredBotLoadMP( true, true, nullptr, 1001 ) );
static_assert( !jkx::DeferredBotLoadMP( true, true, "", 1001 ) );
static_assert( jkx::DeferredPlayerFramesMP( 9, true ) == 10 );
static_assert( jkx::DeferredPlayerFramesMP( 10, true ) == 11 );
static_assert( jkx::DeferredPlayerFramesMP( 11, true ) == 11 );
static_assert( jkx::DeferredPlayerFramesMP( 10, false ) == 0 );

static_assert( jkx::StartWithBryar( jkx::gameVariant_t::JK3MP, 8 ) );
static_assert( !jkx::StartWithBryar( jkx::gameVariant_t::JK3MP, 16 ) );
static_assert( !jkx::StartWithBryar( jkx::gameVariant_t::JK2MP, 8 ) );
static_assert( jkx::SpawnWeaponSlot( jkx::gameVariant_t::JK3MP, true, true ) == 2 );
static_assert( jkx::SpawnWeaponSlot( jkx::gameVariant_t::JK2MP, true, true ) == 0 );
static_assert( jkx::SpawnWeaponSlot( jkx::gameVariant_t::JK3MP, false, false ) == 12 );

namespace {
constexpr bool CheckSpawnVitals( jkx::gameVariant_t variant, int cap, bool duel, int health, int armor ) {
	const jkx::spawnVitalsMP_t vitals = jkx::SpawnVitalsMP( variant, cap, duel );
	return vitals.health == health && vitals.armor == armor;
}

static_assert( CheckSpawnVitals( jkx::gameVariant_t::JK2MP, 100, true, 125, 25 ) );
static_assert( CheckSpawnVitals( jkx::gameVariant_t::JK2MP, 120, false, 150, 30 ) );
static_assert( CheckSpawnVitals( jkx::gameVariant_t::JK3MP, 99, false, 123, 24 ) );
static_assert( CheckSpawnVitals( jkx::gameVariant_t::JK3MP, 100, false, 125, 25 ) );
static_assert( CheckSpawnVitals( jkx::gameVariant_t::JK3MP, 101, false, 125, 25 ) );
static_assert( CheckSpawnVitals( jkx::gameVariant_t::JK3MP, 124, false, 125, 31 ) );
static_assert( CheckSpawnVitals( jkx::gameVariant_t::JK3MP, 125, false, 125, 31 ) );
static_assert( CheckSpawnVitals( jkx::gameVariant_t::JK3MP, 150, false, 150, 37 ) );
static_assert( CheckSpawnVitals( jkx::gameVariant_t::JK3MP, 100, true, 100, 0 ) );
static_assert( CheckSpawnVitals( jkx::gameVariant_t::JK3MP, 132, true, 132, 0 ) );
static_assert( CheckSpawnVitals( jkx::gameVariant_t::JK3MP, 90, true, 90, 0 ) );
constexpr jkx::spawnVitalsMP_t teamStart = jkx::SpawnVitalsMP( jkx::gameVariant_t::JK3MP, 120, false );
static_assert( jkx::SiegeSpawnVitalsJK3MP( teamStart, 0, 0 ).health == 125 );
static_assert( jkx::SiegeSpawnVitalsJK3MP( teamStart, 0, 0 ).armor == 0 );
static_assert( jkx::SiegeSpawnVitalsJK3MP( teamStart, 90, 45 ).health == 90 );
static_assert( jkx::SiegeSpawnVitalsJK3MP( teamStart, 90, 45 ).armor == 45 );
} // namespace

#include "ForceReserveTest.inl"
#include "ForceMenuTest.inl"
#include "ForceRankEventTest.inl"
#include "CampaignForceLifecycleTest.inl"
#include "ForceReserveMPTest.inl"
#include "D9CarrierTest.inl"
#include "D9BrushTest.inl"
#include "D9ItemTest.inl"
#include "D10RoundTest.inl"
#include "D10UndoTest.inl"
#include "D10SwitchTest.inl"
#include "D10WaveTest.inl"
#include "B0VoteTest.inl"
#include "B0AdmissionTest.inl"
#include "B0RosterTest.inl"
#include "B0FrameTest.inl"
#include "B1TravelTest.inl"
#include "B1JumpTest.inl"
#include "B1GoalTest.inl"
#include "B2HearingTest.inl"
#include "B2PerceptionTest.inl"
#include "B2PersonalityTest.inl"
#include "B3AimTest.inl"
#include "B3WeaponTest.inl"
#include "B3TrapTest.inl"
#include "B3EngagementTest.inl"
#include "B4PriorityTest.inl"
#include "B4CampTest.inl"
#include "B4ForceTest.inl"
#include "B4DuelTest.inl"
#include "B5AidTest.inl"
#include "B5TeamTest.inl"
#include "src/game/jkx/mp/ai/BotObjectiveAim.h"

static_assert( jkx::BotAimObjectiveMP( 1, true, false, 0 ) );
static_assert( !jkx::BotAimObjectiveMP( 1, true, true, 256 ) );
static_assert( jkx::BotAimObjectiveMP( 1, true, true, 257 ) );
static_assert( !jkx::BotAimObjectiveMP( 0, true, false, 0 ) );
static_assert( !jkx::BotAimObjectiveMP( 1, false, false, 0 ) );
static_assert( jkx::BotObjectiveConeMP( -15, 15 ) );
static_assert( !jkx::BotObjectiveConeMP( -16, 0 ) && !jkx::BotObjectiveConeMP( 0, 16 ) );
#include "B6OrderTest.inl"
#include "B6GoalTest.inl"
#include "B6BindingTest.inl"
#include "B5FlagTest.inl"
#include "ForceEligibilityTest.inl"
#include "ForceTargetMPTest.inl"
#include "ForceCounterSPTest.inl"
#include "ThrowDefenseTest.inl"
#include "ThrowActorTest.inl"
#include "ScriptThrowTest.inl"
#include "ThrowMPTest.inl"
#include "JumpSPTest.inl"
#include "JumpMPTest.inl"
static_assert( jkx::JumpDamageMP( 45, false, false, false, 8 ) == 0 );
static_assert( jkx::JumpDamageMP( 15, true, true, false, 8 ) == 0 );
static_assert( jkx::JumpDamageMP( 61, true, false, true, 8 | 32 ) == 0 );
static_assert( jkx::JumpDamageMP( 61, true, false, true, 32 ) == 61 );
static_assert( jkx::FallCueMP( 61, false, false ) == jkx::fallCueMP_t::VoiceSplat );
#include "ChargedJumpTest.inl"
static_assert( !jkx::KylePullReadyJK3( true, true, 1, 2999, 3000 ) );
static_assert( jkx::KylePullReadyJK3( true, true, 1, 3000, 3000 ) );
static_assert( !jkx::KylePullReadyJK3( false, true, 1, 3000, 3000 ) );
static_assert( !jkx::KylePullReadyJK3( true, true, 0, 3000, 3000 ) );
static_assert( !jkx::KylePullReadyJK3( true, false, 1, 3000, 3000 ) );
static_assert( !jkx::TakeSaberAllowedJK3( 2, true, true ) );
static_assert( !jkx::TakeSaberAllowedJK3( 3, true, false ) );
static_assert( jkx::TakeSaberAllowedJK3( 3, true, true ) );
#include "ForceInputTest.inl"

namespace {
#include "ForceAllocationJK2MPTest.inl"
using allocation		  = jkx::forceLoadout_t;
constexpr allocation dark = jkx::LegalizedForcePowers( "7-2-111111111111111111", 7, false, 0, false, 0 );
static_assert( dark.level[ allocation::Heal ] == 0 && dark.level[ allocation::Grip ] == 1 );
static_assert( dark.level[ allocation::TeamForce ] == 0 && dark.level[ allocation::TeamHeal ] == 0 );
constexpr allocation blue =
	jkx::LegalizedForcePowers( "7-2-111111111111111111", 7, false, 1, true, 1 << allocation::Speed );
static_assert( blue.side == 1 && blue.level[ allocation::TeamHeal ] == 1 && !blue.level[ allocation::Grip ] &&
			   !blue.level[ allocation::Speed ] );
constexpr allocation low = jkx::LegalizedForcePowers( "7-1-032330000000001333", 1, false, 0, false, 0 );
static_assert( low.level[ allocation::Levitation ] == 1 && low.level[ allocation::SaberOffense ] == 1 );
constexpr allocation invalid = jkx::LegalizedForcePowers( "short", 0, true, 0, false, 0 );
static_assert( invalid.level[ allocation::SaberOffense ] == 1 && invalid.level[ allocation::SaberDefense ] == 1 );
constexpr allocation unarmed = jkx::LegalizedForcePowers( "7-1-010000000000000033", 7, false, 0, false, 0 );
static_assert( !unarmed.level[ allocation::SaberDefense ] && !unarmed.level[ allocation::SaberThrow ] );
}

static_assert( jkx::PistolDamageMP( false, 1 ) == 10 );
static_assert( jkx::PistolDamageMP( true, 1 ) == 15 );
static_assert( jkx::PistolDamageMP( true, 3 ) == 51 );
static_assert( jkx::PistolDamageMP( true, 5 ) == 85 );
static_assert( jkx::pistolSpeedMP == 1600 );
static_assert( jkx::PistolRadiusMP( 1 ) == 0.5f && jkx::PistolRadiusMP( 5 ) == 2.5f );

static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_READY, 2, 351, 0, 0, 100, 350 ) == 1 );
static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_READY, 2, 350, 0, 0, 100, 350 ) == 0 );
static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_A_T2B, 6, 250, 100, 400, 0, 350 ) == 70 );
static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_A_T2B, 7, 175, 100, 400, 0, 350 ) == 35 );
static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_A_T2B, 7, 399, 100, 400, 0, 350 ) == 2 );
static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_A_BACK, 6, 250, 100, 400, 0, 350 ) == 90 );
static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_A_T2B, 3, 250, 100, 400, 0, 350 ) == 120 );
static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_A_T2B, 3, 175, 100, 400, 0, 350 ) == 60 );
static_assert( jkx::SaberBodyDamageJK3MP( jkx::LS_A_T2B, 35, true, false, 0 ) == 24 );
static_assert( jkx::SaberBodyDamageJK3MP( jkx::LS_A_T2B, 60, true, false, 0 ) == 30 );
static_assert( jkx::SaberBodyDamageJK3MP( jkx::LS_A_T2B, 60, false, false, 0 ) == 90 );
static_assert( jkx::SaberBodyDamageJK3MP( jkx::LS_A_T2B, 60, true, true, 0 ) == 60 );
static_assert( jkx::SaberBodyDamageJK3MP( jkx::LS_A_T2B, 10, true, false, 1 ) == 10 );
static_assert( jkx::SaberBodyDamageJK3MP( jkx::LS_A_T2B, 3, false, false, 1 ) == 4 );
static_assert( jkx::SaberPowerJK3MP( jkx::LS_A_FLIP_SLASH, 2, 600, 1000 ) == 0 );
static_assert( jkx::SaberPowerJK3MP( jkx::LS_A_FLIP_SLASH, 2, 600, 1001 ) == 3 );
static_assert( jkx::SaberRateJK3MP( jkx::LS_A_T2B, 1, 2, true, 10, 0, 0 ) == 5.0f );
static_assert( jkx::SaberRateJK3MP( jkx::LS_A_T2B, 1, 2, false, 10, 0, 0 ) == 10.0f );
static_assert( jkx::SaberRateJK3MP( jkx::LS_READY, 1, 0, false, 10, 0, 0 ) == 0.0f );
static_assert( jkx::SaberRateJK3MP( jkx::LS_READY, 2, 0, false, 10, 0, 0 ) == 1.0f );
static_assert( jkx::SaberRateJK3MP( jkx::LS_R_T2B, 1, 0, false, 10, 0, 0 ) == 1.0f );
static_assert( jkx::SaberRayDamageJK3MP( 10.0f, 20.0f, 0.5f ) == jkx::SaberRayDamageJK3MP( 5.0f, 20.0f, 1.0f ) );

static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_A_FLIP_STAB, 2, 250, 100, 400, 0, 0 ) == 85 );
static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_A_FLIP_STAB, 2, 280, 100, 400, 0, 0 ) == 2 );
static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_A_LUNGE, 1, 280, 100, 400, 0, 0 ) == 2 );

constexpr bool AcademyWoundRecovery( ) {
	int idle   = 0;
	int attack = 0;
	jkx::RecordSaberWoundJK3MP( 50, jkx::saberContact_t::MISS, idle, attack, 0 );
	if ( idle || attack ) {
		return false;
	}
	jkx::RecordSaberWoundJK3MP( 100, jkx::saberContact_t::HIT, idle, attack, 1 );
	if ( idle != 450 || attack != 0 ) {
		return false;
	}
	jkx::RecordSaberWoundJK3MP( 100, jkx::saberContact_t::HIT, idle, attack, 0 );
	return idle == 450 && attack == 200 &&
		   !jkx::SaberTraceDamageJK3MP( jkx::LS_A_T2B, 2, 200, 100, 400, attack, idle ) &&
		   jkx::SaberTraceDamageJK3MP( jkx::LS_A_T2B, 2, 201, 100, 400, attack, idle ) == 60;
}

static_assert( AcademyWoundRecovery( ) );
static_assert( jkx::SaberAttackDamageJK3MP( 1, 3.0f ) == 1 );
static_assert( jkx::SaberAttackDamageJK3MP( 35, 0.5f ) == 17 );
static_assert( jkx::SaberAttackDamageJK3MP( 20, 0.0f ) == 0 );

constexpr bool AcademyWoundSettings( ) {
	int idle   = 0;
	int attack = 40;
	jkx::RecordSaberWoundJK3MP( 100, jkx::saberContact_t::BODY_PARRY, idle, attack, 0, 60, 25 );
	if ( idle != 160 || attack != 40 ) {
		return false;
	}
	jkx::RecordSaberWoundJK3MP( 100, jkx::saberContact_t::CLASH, idle, attack, 1, 0, 25 );
	if ( idle != 100 || attack != 125 ) {
		return false;
	}
	jkx::RecordSaberWoundJK3MP( 200, jkx::saberContact_t::HIT, idle, attack, 0, 45, 25 );
	return idle == 245 && attack == 300;
}

static_assert( AcademyWoundSettings( ) );
static_assert( !jkx::AllowDuelSuicideMP( false, true, true, 2 ) );
static_assert( jkx::AllowDuelSuicideMP( true, true, true, 2 ) );
static_assert( !jkx::AllowDuelSuicideMP( true, false, true, 3 ) );
static_assert( jkx::AllowDuelSuicideMP( true, false, true, 1 ) );
static_assert( jkx::AllowDuelSuicideMP( false, false, false, 2 ) );

namespace {
constexpr bool OutcastRegenDeadlines( ) {
	int energy	 = 95;
	int deadline = 100;
	if ( jkx::RegenerateForceJK2MP( 100, 200, false, false, deadline, energy ) ||
		 jkx::RegenerateForceJK2MP( 500, 200, true, false, deadline, energy ) || deadline != 100 || energy != 95 ) {
		return false;
	}
	if ( jkx::RegenerateForceJK2MP( 1000, 200, false, false, deadline, energy ) != 1 || deadline != 1200 ||
		 energy != 96 ) {
		return false;
	}
	if ( jkx::RegenerateForceJK2MP( 1201, 200, false, true, deadline, energy ) != 4 || energy != 100 ) {
		return false;
	}
	return !jkx::RegenerateForceJK2MP( 1500, 200, false, true, deadline, energy ) && deadline == 1700;
}

static_assert( OutcastRegenDeadlines( ) );

constexpr bool AcademyRegenDeadlines( ) {
	int energy	 = 50;
	int deadline = 0;
	if ( jkx::RegenerateForceJK3MP( 1000, 120, true, false, deadline, energy ) || deadline != 1000 ) {
		return false;
	}
	if ( jkx::RegenerateForceJK3MP( 1240, 120, false, false, deadline, energy ) != 2 || deadline != 1240 ) {
		return false;
	}
	if ( jkx::RegenerateForceJK3MP( 1241, 120, false, true, deadline, energy ) != 6 || energy != 58 ) {
		return false;
	}
	return jkx::RegenerateForceJK3MP( 10000, 120, false, false, deadline, energy ) == 42 && energy == 100 &&
		   deadline == 10000;
}

static_assert( AcademyRegenDeadlines( ) );
static_assert( jkx::ForceRegenIntervalJK3MP( 200, true, 0, 10 ) == 120 );
static_assert( jkx::ForceRegenIntervalJK3MP( 200, true, 1, 10 ) == 126 );
static_assert( jkx::ForceRegenIntervalJK3MP( 200, true, 0, 0 ) == 140 );
static_assert( jkx::ForceRegenIntervalJK3MP( 200, false, 1, 10 ) == 200 );
static_assert( jkx::ForceRegenIntervalJK3MP( 0, false, 0, 0 ) == 1 );
static_assert( jkx::SaberInSpecialJK3MP( jkx::LS_A_BACKSTAB ) );
static_assert( jkx::SaberInSpecialJK3MP( jkx::LS_HILT_BASH ) );
static_assert( !jkx::SaberInSpecialJK3MP( jkx::LS_A_T2B ) );
using jkx::duelTeam_t;
static_assert( !jkx::CanChangeDuelTeam( duelTeam_t::LONE, duelTeam_t::LONE, 5000, 0 ) );
static_assert( !jkx::CanChangeDuelTeam( duelTeam_t::DOUBLE, duelTeam_t::LONE, 4999, 5000 ) );
static_assert( jkx::CanChangeDuelTeam( duelTeam_t::DOUBLE, duelTeam_t::FREE, 5000, 5000 ) );
static_assert( !jkx::CanChangeDuelTeam( duelTeam_t::LONE, duelTeam_t::UNASSIGNED, 6000, 0 ) );
static_assert( !jkx::CanChangeDuelTeam( duelTeam_t::LONE, static_cast<duelTeam_t>( 255 ), 6000, 0 ) );
constexpr duelTeam_t waitingDuelists[] = { duelTeam_t::FREE, duelTeam_t::DOUBLE, duelTeam_t::LONE, duelTeam_t::DOUBLE,
										   duelTeam_t::LONE };
static_assert( jkx::powerDuelCount_t{ }.InitialTeam( ) == duelTeam_t::DOUBLE );
static_assert( jkx::powerDuelCount_t{ 0, 1 }.InitialTeam( ) == duelTeam_t::LONE );
static_assert( jkx::powerDuelCount_t{ 1, 1 }.InitialTeam( ) == duelTeam_t::DOUBLE );
static_assert( jkx::powerDuelCount_t{ 1, 2 }.InitialTeam( ) == duelTeam_t::LONE );
static_assert( jkx::NextPowerDuelPlayer( { }, waitingDuelists, 3 ) == -1 );
static_assert( jkx::NextPowerDuelPlayer( { }, waitingDuelists, 5 ) == 1 );
static_assert( jkx::NextPowerDuelPlayer( { 0, 2 }, waitingDuelists, 5 ) == 2 );
static_assert( jkx::NextPowerDuelPlayer( { 1, 1 }, waitingDuelists + 2, 3 ) == 1 );
static_assert( jkx::NextPowerDuelPlayer( { 1, 2 }, waitingDuelists, 5 ) == -1 );
static_assert( jkx::PowerDuelHealth( duelTeam_t::LONE, 2, 7, 150, 90 ) == 132 );
static_assert( jkx::PowerDuelHealth( duelTeam_t::LONE, 3, 0, 200, 80 ) == 150 );
static_assert( jkx::PowerDuelHealth( duelTeam_t::DOUBLE, 3, 10, 200, 80 ) == 100 );
}

static_assert( !jkx::DuelWinLimitReached( 100, 0 ) );
static_assert( !jkx::DuelWinLimitReached( 9, 10 ) );
static_assert( jkx::DuelWinLimitReached( 10, 10 ) );
static_assert( jkx::DuelWinLimitReached( 3, 2 ) );
static_assert( jkx::DuelLoserMP( 0, 2, 3, 1, 5, 100, -1 ) == 2 );
static_assert( jkx::DuelLoserMP( 0, 2, 1, 1, 99, 100, -1 ) == 0 );
static_assert( jkx::DuelLoserMP( 2, 0, 1, 1, 100, 100, -1 ) == 2 );
static_assert( jkx::DuelLoserMP( 0, 2, 1, 1, 100, 100, 0 ) == 0 );
static_assert( jkx::DuelLoserMP( 0, 2, 1, 1, 100, 100, -2 ) == -1 );
static_assert( jkx::DuelLoserMP( 0, -1, 0, 0, 100, 0, -1 ) == -1 );
static_assert( jkx::CheckArmorMP( 1, 25, false, false ).healthDamage == 0 );
static_assert( jkx::CheckArmorMP( 1, 25, false, false ).shieldSpent == 1 );
static_assert( jkx::CheckArmorMP( 60, 24, false, false ).healthDamage == 36 );
static_assert( jkx::CheckArmorMP( 35, 0, false, false ).healthDamage == 35 );
static_assert( jkx::CheckArmorMP( 7, 25, true, false ).shieldSpent == 4 );
static_assert( jkx::CheckArmorMP( 7, 25, false, true ).shieldSpent == 3 );
static_assert( jkx::SelfDamageMP( 0, true, false ) == 0 );
static_assert( jkx::SelfDamageMP( 1, true, false ) == 1 );
static_assert( jkx::SelfDamageMP( 17, true, false ) == 8 );
static_assert( jkx::SelfDamageMP( 17, true, true ) == 25 );
static_assert( jkx::SelfDamageMP( 17, false, true ) == 17 );
static_assert( jkx::CheckArmorMP( jkx::SelfDamageMP( 17, true, false ), 11, false, false ).shieldSpent == 8 );
static_assert( jkx::HealthDamageMP( jkx::CheckArmorMP( 20, 7, false, false ).healthDamage, true ) == 4 );
static_assert( jkx::HealthDamageMP( 2, true ) == 1 );
static_assert( jkx::HealthDamageMP( 0, true ) == 0 );
static_assert( jkx::HealthDamageMP( 13, false ) == 13 );
static_assert( !jkx::PlayerDamageAllowedMP( 2999, 3000, true, false, false ) );
static_assert( jkx::PlayerDamageAllowedMP( 3000, 3000, true, false, false ) );
static_assert( jkx::PlayerDamageAllowedMP( 30, 0, true, false, false ) );
static_assert( !jkx::PlayerDamageAllowedMP( 3001, 3000, true, true, false ) );
static_assert( jkx::PlayerDamageAllowedMP( 10, 3000, false, false, false ) );
static_assert( !jkx::PlayerDamageAllowedMP( 10, 0, false, false, true ) );
static_assert( jkx::SiegeDamageMP( 15, true, true, false ) == 11 );
static_assert( jkx::SiegeDamageMP( 15, false, true, false ) == 15 );
static_assert( jkx::SiegeDamageMP( 15, false, false, true ) == 60 );
static_assert( jkx::SiegeDamageMP( 29, false, false, true ) == 100 );
static_assert( jkx::SiegeDamageMP( 104, false, false, true ) == 104 );

static_assert( jkx::TeamPowerAmount( 0 ) == 0 && jkx::TeamPowerAmount( 1 ) == 50 );
static_assert( jkx::TeamPowerAmount( 2 ) == 33 && jkx::TeamPowerAmount( 3 ) == 25 );
static_assert( jkx::TeamPowerRadius( 1 ) == 256 && jkx::TeamPowerRadius( 2 ) == 384 &&
			   jkx::TeamPowerRadius( 3 ) == 512 );
static_assert( !jkx::CanUseTeamPower( 0, 100, 1, 0 ) && !jkx::CanUseTeamPower( 3, 24, 1, 0 ) );
static_assert( !jkx::CanUseTeamPower( 1, 50, 2000, 2000 ) && jkx::CanUseTeamPower( 1, 50, 2001, 2000 ) );
static_assert( jkx::TeamPowerCost( 2 ) == 33 && jkx::CanUseTeamPower( 3, 25, 1, 0 ) );

constexpr bool CheckSaberSession( jkx::gameVariant_t variant, jkx::gameVariant_t other ) {
	jkx::saberSession_t		session;
	const jkx::saberStyle_t style = { 3, 1 };
	if ( session.Begin( { 4, variant, 1, false }, 0 ) ||
		 session.Begin( { 4, variant, 1, false }, style.saberAnimLevel ) != 3 ) {
		return false;
	}
	session.saberLevel	  = style.saberAnimLevel;
	const int transferred = session.Begin( { 4, variant, 1, false }, 0 );
	if ( transferred != 3 || jkx::SpawnSaberStyle( transferred, 2 ) != 2 ||
		 session.Begin( { 4, variant, 1, false }, 0 ) ) {
		return false;
	}
	session.saberLevel			= style.saberAnimLevel;
	jkx::saberSession_t changed = session;
	if ( changed.Begin( { 4, other, 1, false }, 0 ) ) {
		return false;
	}
	changed = session;
	if ( changed.Begin( { 5, variant, 1, false }, 0 ) ) {
		return false;
	}
	changed = session;
	return !changed.Begin( { 4, variant, 2, false }, 0 ) && !session.Begin( { 4, variant, 1, true }, 0 );
}

static_assert( CheckSaberSession( jkx::gameVariant_t::JK2MP, jkx::gameVariant_t::JK3MP ) );
static_assert( CheckSaberSession( jkx::gameVariant_t::JK3MP, jkx::gameVariant_t::JK2MP ) );

static_assert( jkx::SpawnSaberStyleJK2MP( 0, 3, false ).saberAnimLevel == 1 );
static_assert( jkx::SpawnSaberStyleJK2MP( 0, 3, true ).saberAnimLevel == 2 );
static_assert( jkx::SpawnSaberStyleJK2MP( 3, 3, true ).saberAnimLevel == 3 );
static_assert( jkx::SpawnSaberStyleJK2MP( 1, 3, false ).saberAnimLevel == 1 );
static_assert( jkx::SpawnSaberStyleJK2MP( 3, 3, false ).saberAnimLevel == 3 );
static_assert( jkx::SpawnSaberStyleJK2MP( 3, 1, false ).saberAnimLevel == 1 );
static_assert( jkx::SpawnSaberStyleJK2MP( 3, 3, false ).saberCycleQueue == 0 );

static_assert( jkx::SpawnSaberStyle( 0, 3 ) == 1 && jkx::SpawnSaberStyle( 7, 3 ) == 1 );
static_assert( jkx::SpawnSaberStyle( 2, 3 ) == 2 && jkx::SpawnSaberStyle( 3, 3 ) == 3 );
static_assert( jkx::SpawnSaberStyle( 3, 1 ) == 1 && jkx::SpawnSaberStyle( 3, 0 ) == 1 );

#include "src/game/jkx/mp/Pickup.h"
#include "ArenaItemsTest.inl"
#include "H1MediaTest.inl"
#include "H1ModelTest.inl"
#include "H2PortalTest.inl"
#include "H3PoseTest.inl"
#include "H3AimTest.inl"
#include "X4CampaignTest.inl"
#include "X20DroidTest.inl"
#include "X4PoseMPTest.inl"
#include "X4BoundsTest.inl"
#include "X4HoldsTest.inl"
#include "X4AxisTest.inl"
#include "X4OrbitTest.inl"
#include "X4ReceiverTest.inl"
#include "X4ScaleTest.inl"
#include "X4ActorEventTest.inl"
#include "X4EventMPTest.inl"
#include "X4CorpseMPTest.inl"
#include "X4DissolveTest.inl"
#include "X4PainTest.inl"
#include "X5PrintTest.inl"
#include "X5VoiceTest.inl"
#include "X5CueTest.inl"
#include "X5SpeechTest.inl"
#include "X5RunnerTest.inl"
#include "X5VariableTest.inl"
#include "X5RoffTest.inl"
#include "X5AnimationTest.inl"
#include "H4ContactTest.inl"
#include "H4ReplicaTest.inl"
#include "H4SpeechTest.inl"
#include "H5ViewTest.inl"
#include "H5AttackTest.inl"
#include "H5ArenaTest.inl"
#include "H5SeatTest.inl"
#include "H6TintTest.inl"
#include "H6OverlayTest.inl"
#include "H6FeedbackTest.inl"
#include "H6TimeTest.inl"
#include "H7AmbientTest.inl"
#include "H7ArenaTest.inl"
#include "H7MotorTest.inl"
#include "H7SoundTest.inl"
#include "H8LifetimeTest.inl"
#include "H8LoopTest.inl"
#include "H9FlashTest.inl"
#include "H9CylinderTest.inl"
#include "H9BezierTest.inl"
#include "H9GlassTest.inl"
#include "H10WeaponTest.inl"
#include "H10BeamTest.inl"
#include "H10RemoteTest.inl"
#include "H10TargetTest.inl"
#include "H11ShieldTest.inl"
#include "H11GlassTest.inl"
#include "H11DisintegrateTest.inl"
#include "H11ImpactTest.inl"
#include "H12SpeedTest.inl"
#include "H12SPTest.inl"
#include "H12SharedTest.inl"
#include "H12MPTest.inl"
#include "H13MPTest.inl"
#include "H13SPTest.inl"
#include "H13WalkerTest.inl"
#include "H14LayersTest.inl"
#include "H14MPTest.inl"
#include "H14SPTest.inl"
#include "H15FeedbackTest.inl"
#include "H16PickupTest.inl"
#include "H17PowersTest.inl"
#include "X19BodyTest.inl"
#include "H17LockTest.inl"
#include "H17TargetTest.inl"
#include "TailXL.inl"
#include "PolygonXL.inl"
#include "TargetBeamXL.inl"
#include "MarkArenaXL.inl"
#include "OwnerDrawXL.inl"
#include "CampaignFadeXL.inl"
#include "SetupXL.inl"
#include "ControlBarXL.inl"
#include "CrystalXL.inl"
#include "SeatAimXL.inl"
#include "NPCPickupXL.inl"
#include "ReticleXL.inl"
#include "H17OpticsTest.inl"
#include "H18NoticeTest.inl"
#include "H18PoseTest.inl"
#include "H18ResultTest.inl"
#include "X6ResultTest.inl"
#include "X6PropTest.inl"
#include "H19ClockTest.inl"
#include "H19MatchTest.inl"
#include "H19LagTest.inl"
#include "H19ScoreTest.inl"
#include "H20TellTest.inl"
#include "H20ChatTest.inl"
#include "H20SoundTest.inl"
#include "H20VoiceTest.inl"
#include "H21ClockTest.inl"
#include "H21FlagsTest.inl"
#include "H21MenuTest.inl"
#include "H21RadarTest.inl"
#include "H21TeamTest.inl"
#include "H22ArenaTest.inl"
#include "H22CampaignTest.inl"
#include "H23ArenaTest.inl"
#include "H23CampaignTest.inl"
#include "H23PreviewTest.inl"
#include "H23ScrollTest.inl"
#include "TextMetricsXL.inl"
#include "CampaignScrollXL.inl"
#include "SiegeScrollXL.inl"
#include "RulesXL.inl"
#include "H24ArenaTest.inl"
#include "H24BotTest.inl"
#include "H24CampaignTest.inl"
#include "H24PresetTest.inl"
#include "H25ScreenshotTest.inl"
#include "src/framework/jkx/CreditTiming.h"
#include "src/game/jkx/sp/Credits.h"

static_assert( jkx::CreditAlpha( 500 ) == .5f );
static_assert( jkx::CreditAlpha( 2500 ) == 1.f );
static_assert( jkx::CreditAlpha( 3500 ) == .5f );
static_assert( jkx::CreditAlpha( 4000 ) == 0.f );
static_assert( jkx::CreditScroll( 15000 ) == 480 );
#include "H16SelectorsTest.inl"
#include "H16MPTest.inl"
#include "H16SPTest.inl"
#include "H15DialsTest.inl"
#include "X6DialTest.inl"
#include "X6TextTest.inl"
#include "X6CenterTest.inl"
#include "X6LayerTest.inl"
#include "X6ArenaMenuTest.inl"
#include "X6CampaignMenuTest.inl"
#include "X6MenuTransitionTest.inl"
#include "X6TeamControlsTest.inl"
#include "X6StackCampaignTest.inl"
#include "X6MenuConditionTest.inl"
#include "X6CampaignEventsTest.inl"
#include "X6ArenaEventsTest.inl"
#include "X6DatapadEventsTest.inl"
#include "X6CampaignLayoutTest.inl"
#include "X6PlayerSetupTest.inl"
#include "NamePaintTest.inl"
#include "ControlBindingTest.inl"
#include "X6NameFieldTest.inl"
#include "NameEditXL.inl"
static_assert( jkx::PlayClosingMovie( false, false ) );
static_assert( !jkx::PlayClosingMovie( false, true ) );
static_assert( !jkx::PlayClosingMovie( true, false ) );
#include "X6BrowserTest.inl"
#include "X6ServerCvarTest.inl"
#include "X6CampaignTextTest.inl"
#include "X6ArenaTextTest.inl"
#include "X6CharacterChoiceTest.inl"
#include "X6CaptureTest.inl"
#include "X6MediaTest.inl"
#include "X6ArenaTest.inl"
#include "X7ConfigTest.inl"
#include "X7AnnounceTest.inl"
#include "X7DispatchTest.inl"
#include "X7BoardTest.inl"
#include "X7FlagsTest.inl"
#include "X7SagaTest.inl"
#include "X8CampaignActorTest.inl"
#include "X82MPTest.inl"
#include "X82SPTest.inl"
#include "X82SharedTest.inl"
#include "X84SPTest.inl"
#include "X84MPTest.inl"
#include "X84SharedTest.inl"
#include "X84OrderTest.inl"
#include "X85MPTest.inl"
#include "X85SPTest.inl"
#include "PoseXL.inl"
#include "MatchXL.inl"
#include "SceneXL.inl"
#include "GaitXL.inl"
#include "DeathFxXL.inl"
#include "WinnerXL.inl"
#include "SaberCreationXL.inl"
#include "ObituaryXL.inl"
#include "CursorXL.inl"
#include "XL60FX.inl"
#include "XL70Actor.inl"
#include "XL70Arena.inl"
#include "XL80Arena.inl"
#include "XL80Effects.inl"
#include "EffectSchedule.inl"
#include "XL70Vehicle.inl"
static_assert( jkx::CycleArenaSlot( 1, 28, true ) == 29 );
static_assert( jkx::CycleArenaSlot( 29, 28, false ) == 1 );
static_assert( jkx::CycleArenaSlot( 42, 28, false ) == 2 );
static_assert( jkx::CycleArenaSlot( 2, 0, false ) == 1 );
#include "XL60Script.inl"
#include "../../../src/game/jkx/hud/MenuRect.h"
static_assert( jkx::MenuDismiss( true, false, 45, 50, 45, 35, 550, 335 ) );
static_assert( !jkx::MenuDismiss( true, false, 46, 50, 45, 35, 550, 335 ) );
static_assert( !jkx::MenuDismiss( true, true, 600, 50, 45, 35, 550, 335 ) );
static_assert( !jkx::MenuDismiss( false, false, 600, 50, 45, 35, 550, 335 ) );
#include "EffectChoiceXL.inl"
#include "MatchNextXL.inl"
#include "../../../src/game/jkx/jk3sp/vehicle/Animal.h"
#include "RiderXL.inl"
#include "CreatureXL.inl"
#include "SiegeXL.inl"
#include "X85SharedTest.inl"
#include "X85PistolTest.inl"
#include "X86OrderTest.inl"
#include "X86MPTest.inl"
#include "X86SharedTest.inl"
#include "X86SPTest.inl"
#include "X49SharedTest.inl"
#include "X49SPTest.inl"
#include "X49MPTest.inl"
#include "X50SharedTest.inl"
#include "X50SPTest.inl"
#include "X50MPTest.inl"
#include "X51SharedTest.inl"
#include "X51SPTest.inl"
#include "X51MPTest.inl"
#include "X52SharedTest.inl"
#include "X52SPTest.inl"
#include "X52MPTest.inl"
#include "X53SPTest.inl"
#include "X53SharedTest.inl"
#include "X53MPTest.inl"
#include "X83MPTest.inl"
#include "X83SharedTest.inl"
#include "X83SPTest.inl"
#include "X8MissionMPTest.inl"
#include "X91SPTest.inl"
#include "X91MPTest.inl"
#include "X91ApproachTest.inl"
#include "X92CounterTest.inl"
#include "X92SharedTest.inl"
#include "X93SharedTest.inl"
#include "X93SPTest.inl"
#include "X93MPTest.inl"
#include "X101SharedTest.inl"
#include "X101SPTest.inl"
#include "X101MPTest.inl"
#include "X102SharedTest.inl"
#include "X102SPTest.inl"
#include "X102MPTest.inl"
#include "X103SharedTest.inl"
#include "X103SPTest.inl"
#include "X103MPTest.inl"
#include "X104MPTest.inl"
#include "X104SharedTest.inl"
#include "X104SPTest.inl"
#include "X111SharedTest.inl"
#include "X111SPTest.inl"
#include "X111MPTest.inl"
#include "X112SharedTest.inl"
#include "X112SPTest.inl"
#include "X112MPTest.inl"
#include "X113SharedTest.inl"
#include "X113MPTest.inl"
#include "X121SharedTest.inl"
#include "X121MPTest.inl"
#include "X121SPTest.inl"
#include "X01ReturnSharedTest.inl"
#include "X01ReturnMPTest.inl"
#include "X01ReturnSPTest.inl"

static_assert( jkx::TriggerSideSP( 0, false, false, false ) );
static_assert( jkx::TriggerSideSP( 1, true, false, false ) );
static_assert( !jkx::TriggerSideSP( 2, true, false, false ) );
static_assert( jkx::TriggerSideSP( 2, false, true, false ) );
static_assert( jkx::TriggerSideSP( 3, false, false, true ) );
static_assert( !jkx::TriggerSideSP( 3, false, false, false ) );
static_assert( !jkx::TriggerSideSP( -1, false, true, false ) );

static_assert( jkx::SaberGlowOffset( 1 ) == 4 && jkx::SaberGlowOffset( 14 ) == -9 );
static_assert( jkx::SaberGlowStrength( 0, false, 0.1f ) == 25 / 255.0f );
static_assert( jkx::SaberGlowStrength( 1, true, 0.1f ) == 0.1f );
static_assert( jkx::SaberGlowStrength( 15, false, 0.1f ) == 0.1f );
static_assert( jkx::SaberGlowStrength( 15, true, 0.1f ) == 1.0f );
#include "src/game/jkx/jk3mp/hud/Radar.h"
static_assert( jkx::TargetVehicleAlphaJK3MP( -1 ) == 0 );
static_assert( jkx::TargetVehicleAlphaJK3MP( 1000 ) == 1 );
static_assert( jkx::TargetVehicleAlphaJK3MP( 2000 ) == .5f );
static_assert( jkx::TargetVehicleAlphaJK3MP( 3000 ) == 0 );
static_assert( jkx::VehicleRegionDamageJK3MP( 0x4a, 0 ) == 0 );
static_assert( jkx::VehicleRegionDamageJK3MP( 0x4a, 1 ) == 1 );
static_assert( jkx::VehicleRegionDamageJK3MP( 0x4a, 2 ) == 2 );
static_assert( jkx::VehicleRegionDamageJK3MP( 0x88, 3 ) == 3 );
#include "src/game/jkx/jk3mp/vehicle/PilotTimeout.h"
static_assert( jkx::PilotTimeoutJK3MP( false, false, false, 0, 0, 20000, 0 ) == jkx::pilotTimeout_t::REFRESH );
static_assert( jkx::PilotTimeoutJK3MP( true, true, false, 0, 0, 20000, 0 ) == jkx::pilotTimeout_t::REFRESH );
static_assert( jkx::PilotTimeoutJK3MP( false, true, false, 0, 0, 1, 0 ) == jkx::pilotTimeout_t::DESTROY );
static_assert( jkx::PilotTimeoutJK3MP( false, true, true, 511, 0, 10001, 0 ) == jkx::pilotTimeout_t::REFRESH );
static_assert( jkx::PilotTimeoutJK3MP( false, true, true, 512, 0, 10000, 0 ) == jkx::pilotTimeout_t::WAIT );
static_assert( jkx::PilotTimeoutJK3MP( false, true, true, 512, 0, 10001, 0 ) == jkx::pilotTimeout_t::DESTROY );
static_assert( jkx::PilotTimeoutJK3MP( false, true, true, 120, 120, 25001, 25000 ) == jkx::pilotTimeout_t::DESTROY );
#include "X92SPTest.inl"
#include "X92MPTest.inl"
#include "X7SiegeDamageTest.inl"
static_assert( jkx::SiegeRosterSlotJK3MP( false, 1, 1, 1, 6, 6 ) == 6 );
static_assert( jkx::SiegeRosterSlotJK3MP( false, 2, 2, 1, 4, 6 ) == 0 );
static_assert( jkx::SiegeRosterSlotJK3MP( true, 1, 1, 1, 2, 6 ) == 0 );
static_assert( jkx::SiegeRosterSlotJK3MP( false, 2, 1, 2, 3, 6 ) == 0 );
static_assert( jkx::SiegeRosterSlotJK3MP( false, 1, 1, 1, 7, 6 ) == 0 );
#include "X7ModesTest.inl"
#include "X7SummaryTest.inl"
#include "X7OrdersTest.inl"
#include "X7RotationTest.inl"
#include "../../../src/game/jkx/mp/hud/BotMenu.h"
static_assert( jkx::botMenu_t::Slot( 1, true, 1 ) == 1 );
static_assert( jkx::botMenu_t::Slot( 1, false, 1 ) == 0 );
static_assert( jkx::botMenu_t::Slot( 8, false, 16 ) == 16 );
static_assert( jkx::botMenu_t::Slot( 0, true, 16 ) == 0 );
static_assert( jkx::botMenu_t::RosterIndex( 1, 28 ) == -1 );
static_assert( jkx::botMenu_t::RosterIndex( 2, 28 ) == 0 );
static_assert( jkx::botMenu_t::RosterIndex( 29, 28 ) == 27 );
static_assert( jkx::botMenu_t::RosterIndex( 30, 28 ) == -1 );
#include "X6CampaignTest.inl"
#include "X6ScrollTest.inl"
#include "X6ModelTest.inl"
#include "H15SPTest.inl"
#include "H15MPTest.inl"
static_assert( jkx::RoffClientCues( false, true, false ) );
static_assert( jkx::RoffClientCues( false, false, false ) );
static_assert( jkx::RoffClientCues( true, true, false ) );
static_assert( !jkx::RoffClientCues( true, true, true ) );
static_assert( !jkx::RoffClientCues( true, false, false ) );

static constexpr bool CheckPickupSounds( bool academy ) {
	for ( const jkx::arenaItemDef_t &item : jkx::arenaItems ) {
		const bool audible = item.index[ academy ] && item.type != jkx::arenaItemType_t::TEAM;
		if ( ( jkx::ArenaPickupCue( item, academy ) != nullptr ) != audible ) {
			return false;
		}
	}
	return true;
}

static_assert( CheckPickupSounds( false ) && CheckPickupSounds( true ) );
static_assert( jkx::ArenaPickupCue( *jkx::FindItemByTagMP( jkx::arenaItemType_t::AMMO, 7, false ), false )[ 0 ] ==
			   'w' );
static_assert( jkx::ArenaPickupCue( *jkx::FindItemByTagMP( jkx::arenaItemType_t::HOLDABLE, 10, true ), true )[ 0 ] ==
			   'i' );
#include "CampaignWeaponTriggerTest.inl"
#include "TriggerTest.inl"
#include "WeaponReplacementTest.inl"
#include "WeaponSwitchTest.inl"
#include "GenericCommandTest.inl"
#include "ArenaChargeTest.inl"
#include "ArenaTriggerTest.inl"
#include "RocketInterceptTest.inl"
#include "MissileSpeedTest.inl"
#include "MuzzleTest.inl"
#include "ThermalRollTest.inl"
#include "StickyImpactTest.inl"
#include "TurretLaunchTest.inl"
#include "MissileBounceTest.inl"
#include "LobTest.inl"
#include "TerminalTest.inl"
#include "BryarTest.inl"
#include "DempTest.inl"
#include "DisruptorTest.inl"
#include "ConcussionTest.inl"
#include "StrikeTest.inl"
#include "ArenaEquipmentTest.inl"
#include "MountedMPTest.inl"
#include "MountedSPTest.inl"
static_assert( jkx::WeaponFromRetail( 16, false ) == jkx::weapon_t::WP_BOT_LASER );
static_assert( jkx::WeaponFromRetail( 20, true ) == jkx::weapon_t::WP_BOT_LASER );
static_assert( jkx::WeaponFromRetail( 16, true ) != jkx::weapon_t::WP_BOT_LASER );
static_assert( !jkx::AcademySpecialistWeapon( jkx::weapon_t::WP_BOT_LASER ) );
static_assert( jkx::BotLaserDamageSP( false, 20 ) == 20 && jkx::BotLaserDamageSP( true, 20 ) == 14 );
static_assert( jkx::CinematicBurstSpacing( jkx::weapon_t::WP_BOT_LASER, false, 1 ) == 400 );
static_assert( jkx::PickupSlotMP( false, 1 ) == 0 && jkx::PickupSlotMP( false, 6 ) == 4 );
static_assert( !jkx::SelectablePickupMP( false, 4 ) && jkx::SelectablePickupMP( true, 4 ) );
static_assert( !jkx::SelectablePickupMP( true, 7 ) && !jkx::SelectablePickupMP( true, 9 ) );
static_assert( jkx::SelectablePickupMP( true, 11 ) && jkx::PickupSlotMP( true, 10 ) == 10 );
#include "CampaignMeleeTest.inl"
#include "DeployTest.inl"
#include "ExplosiveTest.inl"
#include "ThermalDropTest.inl"

static_assert( jkx::rocketLock_t::Wedges( 74, false ) == 0 && jkx::rocketLock_t::Wedges( 600, false ) == 8 );
static_assert( jkx::rocketLock_t::Wedges( 1199, true ) == 7 && jkx::rocketLock_t::Wedges( 1200, true ) == 8 );
static_assert( !jkx::rocketLock_t::Guided( 749, false ) && jkx::rocketLock_t::Guided( 750, false ) );
static_assert( !jkx::rocketLock_t::Guided( 1499, true ) && jkx::rocketLock_t::Guided( 1500, true ) );
static_assert( !jkx::rocketLock_t::Replace( true, false, 600, 100 ) );
static_assert( jkx::rocketLock_t::Replace( true, false, 601, 100 ) );
static_assert( !jkx::rocketLock_t::Replace( true, true, 601, 100 ) );
#include "src/game/jkx/weapon/Bowcaster.h"

static_assert( jkx::BowcasterDamageMP( 1 ) == 50 );
static_assert( jkx::BowcasterDamageMP( 3 ) == 40 );
static_assert( jkx::BowcasterDamageMP( 5 ) == 30 );
static_assert( jkx::BowcasterPerfectAim( jkx::gameVariant_t::JK3SP, 2 ) );
static_assert( !jkx::BowcasterPerfectAim( jkx::gameVariant_t::JK3SP, 1 ) );
static_assert( !jkx::BowcasterPerfectAim( jkx::gameVariant_t::JK2SP, 3 ) );
static_assert( !jkx::BowcasterPerfectAim( jkx::gameVariant_t::JK3MP, 3 ) );
static_assert( !jkx::BowcasterPerfectAim( jkx::gameVariant_t::JK2MP, 3 ) );
static_assert( jkx::BowcasterSpeed( 0.0f ) == 1300.0f );
static_assert( jkx::BowcasterSpeed( -1.0f ) == 910.0f );
#include "RicochetTest.inl"
#include "MissileImpactSPTest.inl"
#include "MissileImpactMPTest.inl"
#include "ArenaPrecacheTest.inl"
static_assert( jkx::ArenaWeaponQuantity( 0, 100, true ) == 100 );
static_assert( jkx::ArenaWeaponQuantity( 0, 100, false ) == 50 );
static_assert( jkx::ArenaWeaponQuantity( 11, 5, false ) == 6 );
static_assert( jkx::ArenaWeaponQuantity( -1, 0, true ) == 0 );
static_assert( jkx::ArenaAmmoLimit( 5, 400 ) == 300 && jkx::ArenaAmmoLimit( 7, 400 ) == 300 );
static_assert( jkx::ArenaAmmoLimit( 9, 10 ) == 10 );
static_assert( jkx::ArenaAmmoLimit( 8, 10 ) == 25 && jkx::ArenaAmmoLimit( 10, 5 ) == 10 );
static_assert( jkx::ArenaPickupQuantity( 8 ) == 3 && jkx::ArenaPickupQuantity( 9 ) == 4 );
static_assert( jkx::ArenaPickupQuantity( 10 ) == 3 && jkx::ArenaPickupQuantity( 11 ) == 3 );
static_assert( jkx::ArenaComparisonSlot( 1, false ) == 5 && jkx::ArenaComparisonSlot( 1, true ) == 8 );
static_assert( jkx::ArenaComparisonSlot( 3, true ) == 0 && jkx::ArenaComparisonSlot( 6, true ) == 11 );
static_assert( jkx::ArenaComparisonSlot( 8, true ) == 0 && jkx::ArenaComparisonSlot( 8, false ) == 0 );
static_assert( jkx::FireRule( jkx::weapon_t::WP_REPEATER, true, true ).energyPerShot == 15 );
static_assert( jkx::FireRule( jkx::weapon_t::WP_REPEATER, true, false ).energyPerShot == 8 );
static_assert( jkx::FireRule( jkx::weapon_t::WP_BLASTER_PISTOL, true, true ).fireTime == 800 );
static_assert( jkx::FireRule( jkx::weapon_t::WP_DISRUPTOR, false, true ).energyPerShot == 5 );
static_assert( jkx::ChargeRule( jkx::weapon_t::WP_BLASTER_PISTOL, true ).chargeSub == 0 );
static_assert( jkx::ChargeRule( jkx::weapon_t::WP_DEMP2, true ).energyPerShot == 6 );
static_assert( jkx::RegisterInhibitedItem( jkx::gameVariant_t::JK2MP, true ) );
static_assert( jkx::RegisterInhibitedItem( jkx::gameVariant_t::JK2MP, false ) );
static_assert( !jkx::RegisterInhibitedItem( jkx::gameVariant_t::JK3MP, true ) );
static_assert( jkx::RegisterInhibitedItem( jkx::gameVariant_t::JK3MP, false ) );
static_assert( !jkx::RegisterInhibitedItem( jkx::gameVariant_t::NONE, false ) );
static_assert( jkx::HasSetSaberOnly( 65530, false ) && !jkx::HasSetSaberOnly( 65530, true ) );
static_assert( jkx::HasSetSaberOnly( 524278, true ) && !jkx::HasSetSaberOnly( 524278 ^ ( 1 << 18 ), true ) );
static_assert( jkx::ArenaWeaponDisabled( 1 << 6, 3, true ) && !jkx::ArenaWeaponDisabled( 1 << 6, 3, false ) );
static_assert( jkx::ArenaWeaponDisabled( 1 << 10, 8, false ) && jkx::ArenaWeaponDisabled( 1 << 11, 8, true ) );
static_assert( jkx::ArenaWeaponDisabled( 1 << 4, 0, true ) && jkx::ArenaWeaponDisabled( 1 << 2, 12, true ) );
static_assert( jkx::ArenaWeaponDisabled( 1 << 11, 9, false ) && !jkx::ArenaWeaponDisabled( 1 << 11, 9, true ) );
static_assert( jkx::ArenaWeaponDisabled( 1 << 12, 9, true ) && jkx::ArenaWeaponDisabled( 1 << 12, 10, false ) );
static_assert( jkx::ArenaWeaponDisabled( 1 << 13, 10, true ) && jkx::ArenaWeaponDisabled( 1 << 13, 11, false ) );
static_assert( jkx::ArenaWeaponDisabled( 1 << 14, 11, true ) && !jkx::ArenaWeaponDisabled( 1 << 14, 11, false ) );
static_assert( !jkx::CanGrabArenaWeapon( false, 8, true, 0, 25 ) && jkx::CanGrabDroppedWeapon( false, 8, 0, 25 ) );
static_assert( jkx::CanGrabArenaWeapon( true, 8, false, 25, 25 ) && !jkx::CanGrabArenaWeapon( true, 8, true, 0, 25 ) );
static_assert( jkx::CanGrabArenaWeapon( false, 9, true, 10, 10 ) &&
			   jkx::CanGrabArenaWeapon( false, 11, true, 10, 10 ) );
static_assert( jkx::CanGrabArenaWeapon( true, 10, true, 9, 10 ) && !jkx::CanGrabArenaWeapon( true, 10, true, 10, 10 ) );
static_assert( !jkx::CanGrabArenaWeapon( true, 9, false, 10, 10 ) &&
			   !jkx::CanGrabArenaWeapon( true, 11, true, 20, 10 ) );
static_assert( jkx::ArenaPickupQuantity( 9 ) == 4 && jkx::ArenaPickupQuantity( 10 ) == 3 &&
			   jkx::ArenaPickupQuantity( 11 ) == 3 );
static_assert( jkx::ArenaComparisonSlot( 9, false ) == 0 && jkx::ArenaComparisonSlot( 11, true ) == 0 );
static_assert( jkx::ArenaWeaponQuantity( 6, 0, false ) == 6 && jkx::ArenaWeaponQuantity( -1, 0, false ) == 0 );

static_assert( jkx::CaptureBonusMP( true, jkx::CaptureAssistsMP( true, true, 25000, 24000, 24500 ) ) == 100 );
static_assert( jkx::CaptureBonusMP( false, jkx::CaptureAssistsMP( true, false, 25000, 15000, 15000 ) ) == 25 );
static_assert( jkx::CaptureBonusMP( false, jkx::CaptureAssistsMP( true, false, 25000, 15001, 15000 ) ) == 35 );
static_assert( jkx::CaptureBonusMP( false, jkx::CaptureAssistsMP( true, false, 25000, 15000, 15001 ) ) == 35 );
static_assert( jkx::CaptureBonusMP( false, jkx::CaptureAssistsMP( true, false, 25000, 15001, 15001 ) ) == 45 );
static_assert( jkx::ctfFragCarrierBonus == 20 && jkx::ctfDangerProtectBonus == 5 );
static_assert( jkx::ctfFlagDefenseBonus == 10 && jkx::ctfCarrierProtectBonus == 2 );
static_assert( jkx::ctfFlagBonus == 10 && jkx::ctfRecoveryBonus == 10 );

constexpr bool TestCampaignAnimationRate( ) {
	using jkx::CampaignAnimationRate;
	using jkx::gameVariant_t;
	const float rankThree = CampaignAnimationRate( gameVariant_t::JK2SP, 0.25f, true, false, false, false );
	return rankThree == 4.0f && jkx::CampaignAnimHold( 803, rankThree ) == 200 &&
		   jkx::CampaignAnimHold( 803, 1.0f ) == 803 &&
		   CampaignAnimationRate( gameVariant_t::JK2SP, 0.5f, true, true, false, false ) == 1.0f &&
		   CampaignAnimationRate( gameVariant_t::JK2SP, 0.5f, false, false, true, false ) == 2.0f &&
		   CampaignAnimationRate( gameVariant_t::JK2SP, 0.5f, false, false, false, false ) == 1.0f &&
		   CampaignAnimationRate( gameVariant_t::JK3SP, 0.5f, false, false, false, false ) == 2.0f &&
		   CampaignAnimationRate( gameVariant_t::JK3SP, 0.5f, true, true, false, false ) == 2.0f &&
		   CampaignAnimationRate( gameVariant_t::JK3SP, 0.5f, true, false, false, true ) == 1.0f &&
		   CampaignAnimationRate( gameVariant_t::JK3SP, 0.0f, true, false, false, false ) == 1.0f &&
		   CampaignAnimationRate( gameVariant_t::JK2MP, 0.5f, true, false, false, false ) == 1.0f &&
		   CampaignAnimationRate( gameVariant_t::JK3MP, 0.5f, true, false, false, false ) == 1.0f;
}

static_assert( TestCampaignAnimationRate( ) );

#include "src/game/jkx/entity/TeleportPolicy.h"
static_assert( jkx::TouchTeleport( false, 16, true, false, false ) );
static_assert( !jkx::TouchTeleport( false, 16, true, true, false ) );
static_assert( !jkx::TouchTeleport( false, 4, false, true, false ) );
static_assert( !jkx::TouchTeleport( true, 16, true, false, false ) );
static_assert( !jkx::TouchTeleport( true, 1, false, false, false ) );
static_assert( jkx::TouchTeleport( true, 1, false, false, true ) );
static_assert( jkx::KeepTeleportAngles( true, 1000000.0f ) );
static_assert( !jkx::KeepTeleportAngles( true, 999999.0f ) );
static_assert( !jkx::KeepTeleportAngles( false, 1000000.0f ) );
static_assert( jkx::TeleportFeet( 24 ) == 1 );
static_assert( jkx::TeleportPulseMP( true, true, true, false ) );
static_assert( !jkx::TeleportPulseMP( false, true, true, false ) );
static_assert( !jkx::TeleportPulseMP( true, false, true, false ) );
static_assert( !jkx::TeleportPulseMP( true, true, false, false ) );
static_assert( !jkx::TeleportPulseMP( true, true, true, true ) );
// The destination event uses the raw point before TeleportPlayer raises the feet.
// Spawning and leaving use the current player origin, even below world zero.
static_assert( jkx::TeleportEventHeight( jkx::TeleportFeet( -72.5f ), true ) == -72.5f );
static_assert( jkx::TeleportEventHeight( -96.5f, false ) == -72.5f );

#include "../../src/game/jkx/mp/TeleportEmitterPolicy.h"
static_assert( jkx::BeamOffset( 100, false ) == 300.0f );
static_assert( jkx::BeamOffset( 100, true ) > 314.99f && jkx::BeamOffset( 100, true ) < 315.01f );
static_assert( jkx::BeamOffset( 24, true ) < 99.0f && jkx::BeamOffset( 36, true ) > 101.0f );
static_assert( !jkx::BeamChild( 0.83f ) && jkx::BeamChild( 0.84f ) );

#include "PushTest.inl"
#include "OriginMarkerTest.inl"
#include "NavigationMarkerTest.inl"
#include "WaypointRanksTest.inl"
#include "LocalSoundSetTest.inl"
#include "WaypointPolicyTest.inl"
#include "NavigationRelocationTest.inl"
#include "HazardTest.inl"
#include "ForceAllocationJK3MPTest.inl"

#include "../../../src/game/jkx/gamesys/ClientFrame.h"
static_assert( jkx::FrameDamage( jkx::FrameDamage( 0, 3, 5 ), 0, 4 ) == 12 );
static_assert( jkx::FrameDamage( 200, 1, 2147483647 ) == 255 );
static_assert( jkx::FrameDamage( 254, 2147483647, 0 ) == 255 );
static_assert( jkx::ClientWorldEffects( false, false, false ) );
static_assert( jkx::ClientWorldEffects( true, false, false ) );
static_assert( !jkx::ClientWorldEffects( true, true, false ) );
static_assert( !jkx::ClientWorldEffects( true, false, true ) );
#include "CommandSubjectTest.inl"
#include "ForceStatsTest.inl"
#include "WeaponStatsTest.inl"
#include "D0SessionTest.inl"
#include "H0ConfigTest.inl"
#include "H0DisconnectTest.inl"

constexpr bool CheckLocalSoundTransitionsMP( ) {
	jkx::localSoundsMP_t sounds;
	return !sounds.Transition( 0, true, false ) && sounds.Transition( 0, true, false ) &&
		   !sounds.Transition( 1, true, false ) && sounds.Transition( 1, true, false ) &&
		   !sounds.Transition( 1, false, false ) && !sounds.Transition( 1, true, false ) &&
		   !sounds.Transition( 1, true, true ) && sounds.Transition( 1, true, false );
}

static_assert( CheckLocalSoundTransitionsMP( ) );
#include "JediMercTest.inl"
#include "ArenaTeamTest.inl"
#include "ArenaStartTest.inl"
#include "X6SelectionTest.inl"
