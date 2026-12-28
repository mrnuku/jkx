// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/ItemMotion.h"
#include "../../../src/game/jkx/entity/LimbMotion.h"
#include "../../../src/game/jkx/mp/LimbTrajectory.h"
#include "../../../src/game/jkx/mp/MissileFlight.h"
#include "../../../src/game/jkx/mp/DeathPose.h"
#include "../../../src/game/jkx/mp/DeadSaberPolicy.h"
#include "../../../src/game/jkx/sp/entity/ObjectImpact.h"
#include "../../../src/game/jkx/common/entity/ObjectTrajectory.h"
#include "../../../src/game/jkx/jk3sp/vehicle/Front.h"
#include "../../../src/game/jkx/weapon/ProjectileLaunch.h"

static_assert( jkx::SaberItemPitchJK3( false ) == 90.0f );
static_assert( jkx::SaberItemPitchJK3( true ) == 0.0f );

static_assert( jkx::DeploymentSpeed( jkx::gameVariant_t::JK2SP, 2, false ) == 300 );
static_assert( jkx::DeploymentSpeed( jkx::gameVariant_t::JK3SP, 2, false ) == 300 );
static_assert( jkx::DeploymentSpeed( jkx::gameVariant_t::JK2MP, 2, false ) == 300 );
static_assert( jkx::DeploymentSpeed( jkx::gameVariant_t::JK3MP, 2, false ) == 300 );
static_assert( jkx::DeploymentSpeed( jkx::gameVariant_t::JK2MP, 1, false ) == 256 );
static_assert( jkx::DeploymentSpeed( jkx::gameVariant_t::JK3MP, 1, true ) == 512 );
static_assert( jkx::DeploymentSpeed( jkx::gameVariant_t::JK3SP, 1, true ) == 0 );
static_assert( jkx::DeploymentSpeed( jkx::gameVariant_t::NONE, 2, false ) == 0 );
static_assert( jkx::ThermalSpeedMP( 0 ) == 135 && jkx::ThermalSpeedMP( 135 ) == 135 );
static_assert( jkx::ThermalSpeedMP( 450 ) == 450 && jkx::ThermalSpeedMP( 901 ) == 900 );
static_assert( jkx::ThermalLiftMP( -1 ) == 0 && jkx::ThermalLiftMP( 0 ) == 120 && jkx::ThermalLiftMP( 1 ) == 120 );

static_assert( !jkx::CanCutSpeeder( 30, false, false, 0 ) && !jkx::CanCutSpeeder( 31, true, false, 0 ) );
static_assert( jkx::CanCutSpeeder( 31, false, false, 30 ) && jkx::CanCutSpeeder( 31, false, true, 0 ) );
static_assert( !jkx::CanCutSpeeder( 31, false, true, 1 ) && !jkx::CanCutSpeeder( 31, false, true, 30 ) );
static_assert( jkx::BoostBrokenSpeeder( 100, 200, -0.24f ) && !jkx::BoostBrokenSpeeder( 200, 200, 0 ) );
static_assert( !jkx::BoostBrokenSpeeder( 100, 200, 0.25f ) && !jkx::BoostBrokenSpeeder( 100, 200, -0.25f ) );
static_assert( jkx::LimbLifetimeSP( true, 0 ) == 10000 && jkx::LimbLifetimeSP( true, 5000 ) == 15000 );
static_assert( jkx::LimbLifetimeSP( false, 0 ) == 5000 && jkx::LimbLifetimeSP( false, 10000 ) == 15000 );

static_assert( jkx::ObjectLift( 0, true ) == 100 && jkx::ObjectLift( 0, false ) == 0 );
static_assert( jkx::ObjectLift( -800, true ) == 0 && jkx::ObjectLift( 800, true ) == 0 );
static_assert( jkx::ObjectFriction( 0 ) == 0.975f && jkx::ObjectFriction( -800 ) == 1 );
static_assert( jkx::ObjectDrift( -800, true ) && jkx::ObjectDrift( 0, true ) );
static_assert( !jkx::ObjectDrift( 0, false ) && !jkx::ObjectDrift( 800, true ) );
static_assert( jkx::ObjectFloor( 800, 0.7f ) && !jkx::ObjectFloor( 0, 1 ) );
static_assert( !jkx::ObjectCeilingStop( -800, -0.7f, -39 ) && !jkx::ObjectCeilingStop( -800, -1, -40 ) );
static_assert( jkx::ObjectCeilingStop( -800, -1, -39 ) && !jkx::ObjectCeilingStop( 800, -1, -39 ) );

static_assert( jkx::ObjectImpactContact( 0.0f, true ) && !jkx::ObjectImpactContact( 0.0f, false ) );
static_assert( jkx::ObjectImpactContact( 0.5f, false ) && !jkx::ObjectImpactContact( 1.0f, true ) );
static_assert( jkx::ObjectImpactVerticalSpeed( -300.0f, 800.0f ) == -500.0f );
static_assert( jkx::ObjectImpactVerticalSpeed( 300.0f, -800.0f ) == 500.0f );

static constexpr int BombContactDamage( float speed, bool fragile, bool water ) {
	const float magnitude = jkx::ObjectMagnitude( speed, 0.0f, fragile );
	const float force	  = jkx::ImpactForce( jkx::gameVariant_t::JK3SP, magnitude, 1.0f, water );
	return jkx::ObjectImpactDamage( force, false, false );
}

// No extra direct damage from the ordinary bomb drop. A boosted trDelta
// can reach the threshold against a thin brush at half the usual speed.
static_assert( BombContactDamage( 500.0f, true, false ) == 0 );
static_assert( BombContactDamage( 2499.0f, true, false ) == 0 );
static_assert( BombContactDamage( 2500.0f, true, false ) == 2 );
static_assert( BombContactDamage( 2500.0f, false, false ) == 0 );
static_assert( BombContactDamage( 5000.0f, false, false ) == 2 );
static_assert( BombContactDamage( 5000.0f, false, true ) == 0 );

static constexpr bool CheckObjectImpactCues( ) {
	using variant_t						   = jkx::gameVariant_t;
	constexpr jkx::objectImpactCue_t hurt  = jkx::ObjectImpactCue( variant_t::JK2SP, 0.5f, true, true, 101 );
	constexpr jkx::objectImpactCue_t hit   = jkx::ObjectImpactCue( variant_t::JK2SP, 0.5f, true, false, 101 );
	constexpr jkx::objectImpactCue_t kick  = jkx::ObjectImpactCue( variant_t::JK3SP, 0.0f, true, true, 100 );
	constexpr jkx::objectImpactCue_t heavy = jkx::ObjectImpactCue( variant_t::JK3SP, 0.5f, true, false, 100.5f );
	return hurt.hit && hurt.hurt && !hurt.heavy && !hurt.kick && !hurt.silent && hit.hit && !hit.hurt && !hit.heavy &&
		   !hit.kick && !hit.silent && kick.hit && !kick.hurt && !kick.heavy && kick.kick && !kick.silent &&
		   heavy.hit && !heavy.hurt && heavy.heavy && !heavy.kick && heavy.silent;
}

static constexpr bool NoObjectImpactCue( jkx::objectImpactCue_t cue ) {
	return !cue.hit && !cue.hurt && !cue.heavy && !cue.kick && !cue.silent;
}

static_assert( CheckObjectImpactCues( ) );
static_assert( NoObjectImpactCue( jkx::ObjectImpactCue( jkx::gameVariant_t::JK2SP, 1.0f, true, true, 101 ) ) );
static_assert( NoObjectImpactCue( jkx::ObjectImpactCue( jkx::gameVariant_t::JK3SP, 0.0f, true, false, 101 ) ) );
static_assert( NoObjectImpactCue( jkx::ObjectImpactCue( jkx::gameVariant_t::JK3SP, 0.5f, false, true, 101 ) ) );
static_assert( NoObjectImpactCue( jkx::ObjectImpactCue( jkx::gameVariant_t::JK2MP, 0.5f, true, true, 101 ) ) );
static_assert( NoObjectImpactCue( jkx::ObjectImpactCue( jkx::gameVariant_t::JK3MP, 0.5f, true, true, 101 ) ) );

static_assert( jkx::LimbBounceSP( true ) == 0.5f && jkx::LimbBounceSP( false ) == 0.25f );
static_assert( !jkx::LimbStopsSP( 0.7f, 0 ) && !jkx::LimbStopsSP( 1, 40 ) && jkx::LimbStopsSP( 1, 39 ) );
static_assert( jkx::LIMB_THINK_MSEC == 100 && jkx::EX_PHYS_STEP_MSEC == 50 );
static_assert( jkx::LimbOwnerJK2MP( false, true, 0, 3, 3, true ) );
static_assert( !jkx::LimbSmokeMP( false, true, 400, 400 ) );
static_assert( jkx::LimbSmokeMP( false, true, 400, 401 ) );
static_assert( !jkx::LimbSmokeMP( false, false, 400, 401 ) );
static_assert( !jkx::LimbSmokeMP( true, true, 400, 401 ) );
static_assert( !jkx::LimbOwnerJK2MP( false, true, -1, 4, 3, true ) );
static_assert( !jkx::LimbOwnerJK2MP( false, false, 100, 3, 3, true ) );
static_assert( !jkx::LimbOwnerJK2MP( true, true, -1, 3, 3, true ) );
static_assert( !jkx::LimbOwnerJK2MP( false, true, 0, 3, 3, false ) );
static_assert( jkx::LimbInitialSizeJK2MP( 984, 118 ) && !jkx::LimbInitialSizeJK2MP( 40, 118 ) );
static_assert( !jkx::LimbInitialSizeJK2MP( 40, 123 ) && jkx::LimbInitialSizeJK2MP( 1024, 123 ) );
static_assert( !jkx::LimbInitialSizeJK2MP( 39, 123 ) && !jkx::LimbInitialSizeJK2MP( 41, 123 ) );
static_assert( !jkx::LimbInitialSizeJK2MP( 1023, 123 ) && !jkx::LimbInitialSizeJK2MP( 1025, 123 ) );
static_assert( !jkx::LimbInitialSizeJK2MP( 1032, 124 ) && !jkx::LimbInitialSizeJK2MP( 32, -1 ) );
static_assert( !jkx::LimbInitialVisibleJK2MP( 0, -1 ) && !jkx::LimbInitialVisibleJK2MP( -1, -2 ) );
static_assert( jkx::LimbInitialVisibleJK2MP( 100, 99 ) && !jkx::LimbInitialVisibleJK2MP( 100, 101 ) );

constexpr bool DeferredLimbJK2MP( ) {
	jkx::limbEventMP_t event;
	// Flight expires while the matching death snapshot is in transit.
	// Consume the cut once anyway, rejecting a duplicate even before display.
	if ( !event.Queue( 1, 2, jkx::HL_ARM_LT ) || event.Queue( 1, 2, jkx::HL_HEAD ) || event.Consume( 1, true ) ||
		 event.Consume( 2, false ) || !event.Consume( 2, true ) || event.region != jkx::HL_ARM_LT ||
		 jkx::LimbInitialVisibleJK2MP( 100, 100 ) || event.Queue( 2, 2, jkx::HL_HEAD ) || event.Consume( 2, true ) ) {
		return false;
	}
	return event.Queue( 3, 3, jkx::HL_HEAD ) && event.Consume( 3, true ) && jkx::LimbInitialVisibleJK2MP( 200, 199 );
}
static_assert( DeferredLimbJK2MP( ) );

static_assert( jkx::DeadSaberReboundsMP( 1, false, false ) );
static_assert( !jkx::DeadSaberReboundsMP( 1, true, false ) );
static_assert( jkx::DeadSaberReboundsMP( 1, true, true ) );
static_assert( !jkx::DeadSaberReboundsMP( 0, true, true ) );
static_assert( jkx::DeadSaberDefenseMP( 3, 0, 127 ) == 3 );
static_assert( jkx::DeadSaberDefenseMP( 3, 1, -127 ) == 2 );
static_assert( jkx::DeadSaberDefenseMP( 2, -1, -1 ) == 1 );
static_assert( jkx::DeadSaberDefenseMP( 1, 1, 0 ) == 0 );

constexpr bool DeadSaberOwnerMP( bool academy ) {
	using jkx::DeadSaberActionMP;
	using jkx::deadSaberAction_t;
	return DeadSaberActionMP( academy, false, true, true, true, false, false ) == deadSaberAction_t::Keep &&
		   DeadSaberActionMP( academy, true, false, false, false, true, true ) == deadSaberAction_t::Keep &&
		   DeadSaberActionMP( academy, true, false, true, false, true, true ) == deadSaberAction_t::Drop &&
		   DeadSaberActionMP( academy, true, false, false, true, true, true ) == deadSaberAction_t::Drop &&
		   DeadSaberActionMP( academy, true, false, false, false, false, false ) == deadSaberAction_t::Drop &&
		   DeadSaberActionMP( academy, true, false, false, false, false, true ) == deadSaberAction_t::Drop;
}

static_assert( DeadSaberOwnerMP( false ) && DeadSaberOwnerMP( true ) );
static_assert( jkx::DeadSaberActionMP( false, true, true, false, false, true, true ) == jkx::deadSaberAction_t::Drop );
static_assert( jkx::DeadSaberActionMP( true, true, true, true, true, false, false ) == jkx::deadSaberAction_t::Clear );
static_assert( jkx::DeadSaberActionMP( false, true, false, false, false, true, false ) == jkx::deadSaberAction_t::Drop );
static_assert( jkx::DeadSaberActionMP( true, true, false, false, false, true, false ) == jkx::deadSaberAction_t::Return );
static_assert( jkx::DeadSaberHalfHeightMP( false ) == 3.0f && jkx::DeadSaberHalfHeightMP( true ) == 1.5f );
static_assert( jkx::DEAD_SABER_LEAD == 50 && jkx::DEAD_SABER_BOUNCES == 12 && jkx::DEAD_SABER_LIFETIME == 4000 );
static_assert( !jkx::DeadSaberExpiredMP( 5000, 5000 ) && jkx::DeadSaberExpiredMP( 5001, 5000 ) );
static_assert( jkx::LimbBlendJK3MP( 18000, 1 ) == 0.5f && jkx::LimbBlendJK3MP( 18001, 1 ) == 1.0f );
static_assert( jkx::LimbBlendJK3MP( 4, 0.5f ) == 0.25f && jkx::LimbBlendJK3MP( 4, 3 ) == 1.5f );
static_assert( jkx::LimbImpactJK2MP( 0, true ) && !jkx::LimbImpactJK2MP( 0, false ) );
static_assert( jkx::LimbImpactJK2MP( 0.5f, false ) && !jkx::LimbImpactJK2MP( 1, true ) );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK2MP, 800 * 0.25f, 1, false, 1, 1 ) == 0 );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK2MP, 1999 * 0.25f, 1, false, 1, 1 ) == 0 );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK2MP, 2000 * 0.25f, 1, false, 1, 1 ) == 2 );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK2MP, 3999 * 0.25f, 1, false, 1, 0 ) == 0 );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK2MP, 4000 * 0.25f, 1, false, 1, 0 ) == 2 );
static_assert( jkx::MineImpactMP( jkx::gameVariant_t::JK2MP, 4000 * 0.25f, 1, true, 1, 0 ) == 0 );
static_assert( jkx::LimbReboundsJK2MP( 1, false, false ) && !jkx::LimbReboundsJK2MP( 1, true, false ) );
static_assert( jkx::LimbReboundsJK2MP( 1, true, true ) && !jkx::LimbReboundsJK2MP( 0, true, true ) );
static_assert( jkx::LimbRestDeadlineJK2MP( 1100, 8000 ) == 6100 );
static_assert( jkx::LimbRestDeadlineJK2MP( 1100, 4000 ) == 4000 );
static_assert( jkx::LimbSnapJK2MP( -1.5f, -2 ) == -1 && jkx::LimbSnapJK2MP( -1.5f, 0 ) == 0 );
static_assert( jkx::LimbSnapJK2MP( 1.5f, 0 ) == 1 && jkx::LimbSnapJK2MP( 1.5f, 2 ) == 2 );
static_assert( jkx::ObjectTravelMP( 100, 0.5f ) == -50 && jkx::LimbSpeedJK2MP( 100, 0.5f ) == -300 );
static_assert( jkx::LimbThinkDelaySP( false, true ) == 100 && jkx::LimbThinkDelaySP( true, true ) == 500 );
static_assert( jkx::LimbThinkDelaySP( true, false ) == 100 );
static_assert( jkx::LimbPitchSP( 1, true ) == -90 && jkx::LimbPitchSP( 0, true ) == 90 );
static_assert( jkx::LimbPitchSP( -180, true ) == 90 && jkx::LimbPitchSP( -181, true ) == -90 );
static_assert( jkx::LimbPitchSP( -180, false ) == 180 );
static_assert( jkx::FlatLimbAngle( -90 ) == 0 && jkx::FlatLimbAngle( 91 ) == 180 );
static_assert( !jkx::LimbStopsJK2MP( 0.2f, 0 ) && !jkx::LimbStopsJK2MP( 1, 1600 ) && jkx::LimbStopsJK2MP( 0.21f, 1599 ) );
static_assert( jkx::LimbSlopeJK2MP( 0.7f, -800 ) && !jkx::LimbSlopeJK2MP( 1, 0 ) && !jkx::LimbSlopeJK2MP( 0.69f, -800 ) );
static_assert( jkx::EX_PHYS_STEP_MSEC == 50 && jkx::GravityJK3MP( 510, false ) == 512 );
static_assert( jkx::GravityJK3MP( 15, true ) == 0 && jkx::GravityJK3MP( 15, false ) == 18 );
static_assert( jkx::LimbPhysicsJK3MP( true, false ).mass == 0.08f && jkx::LimbPhysicsJK3MP( false, true ).mass == 0.1f );

static_assert( jkx::ItemContact( false, true, true, 1, 0 ) == jkx::itemContact_t::Remove );
static_assert( jkx::ItemContact( true, true, false, 0, 60 ) == jkx::itemContact_t::Remove );
static_assert( jkx::ItemContact( false, false, true, 1, 0 ) == jkx::itemContact_t::Embedded );
static_assert( jkx::ItemContact( true, false, true, 1, 0 ) == jkx::itemContact_t::Settle );
static_assert( jkx::ItemContact( true, false, false, 0, 0 ) == jkx::itemContact_t::Bounce );
static_assert( jkx::ItemContact( false, false, false, 1, 40 ) == jkx::itemContact_t::Bounce );
static_assert( jkx::ItemContact( false, false, false, 0.1f, 39 ) == jkx::itemContact_t::Settle );

static_assert( jkx::RollWeaponTimeJK3( jkx::RollHold( 750, 1.0f ) ) == 549 );
static_assert( jkx::RollWeaponTimeJK3( jkx::RollHold( 750, 2.0f ) ) == 175 );

// A snapshot starts at the end of the launch or bounce tick. Replay the
// same translate-then-accelerate order as rvPhysics_Particle.
static_assert( jkx::MissileFallMP( -125, 125 ) == 0.0f && jkx::MissileLiftMP( 40, -125 ) == 40 );
static_assert( jkx::MissileFallMP( 125, 125 ) == 0.0f && jkx::MissileLiftMP( 40, 125 ) == -60 );
static_assert( jkx::MissileFallMP( 250, 125 ) == -12.5f && jkx::MissileLiftMP( 40, 250 ) == -160 );
static_assert( jkx::MissileFallMP( 500, 125 ) == -75.0f && jkx::MissileLiftMP( 240, 500 ) == -160 );
static_assert( jkx::MissileFallMP( 0, 125 ) == 0.0f && jkx::MissileLiftMP( 95, 0 ) == 95 );

static bool CheckItemMotion( ) {
	for ( int tic = 16; tic <= 17; ++tic ) {
		const float step   = tic * 0.001f;
		float		lift   = 40.0f;
		float		height = 0.0f;
		for ( int frame = 1; frame <= 60; ++frame ) {
			height += lift * step;
			lift -= 800.0f * step;
			const int	elapsed = frame * tic;
			const float error	= height - ( 40.0f * elapsed * 0.001f + jkx::MissileFallMP( elapsed, tic ) );
			const float drift	= lift - jkx::MissileLiftMP( 40.0f, elapsed );
			if ( error < -0.001f || error > 0.001f || drift < -0.001f || drift > 0.001f ) {
				return false;
			}
		}
	}

	const vector_t mapGravity	= { 12, 0, -320 };
	const vector_t fixedGravity = { 0, 0, -800 };
	if ( ( jkx::TrajectoryGravity( jkx::gameVariant_t::JK2MP, mapGravity ) - fixedGravity ).LengthSqr( ) != 0 ||
		 ( jkx::TrajectoryGravity( jkx::gameVariant_t::JK3MP, mapGravity ) - fixedGravity ).LengthSqr( ) != 0 ||
		 ( jkx::TrajectoryGravity( jkx::gameVariant_t::JK2SP, mapGravity ) - mapGravity ).LengthSqr( ) != 0 ||
		 ( jkx::TrajectoryGravity( jkx::gameVariant_t::JK3SP, mapGravity ) - mapGravity ).LengthSqr( ) != 0 ||
		 ( jkx::TrajectoryGravity( jkx::gameVariant_t::NONE, mapGravity ) - mapGravity ).LengthSqr( ) != 0 ) {
		return false;
	}
	const vector_t arenaGravity = jkx::TrajectoryGravity( jkx::gameVariant_t::JK3MP, mapGravity );
	const vector_t toss			= { 10, 4, 60 };
	const vector_t hit			= jkx::GravityDelta( toss, arenaGravity, 0.125f );
	if ( hit.x != 10 || hit.y != 4 || hit.z != -40 ) {
		return false;
	}

	const vector_t incoming = { 12, 4, -80 };
	const vector_t up = { 0, 0, 1 };
	const vector_t rebound = jkx::BounceItem( incoming, up, 0.5f );
	const vector_t launched = jkx::BounceItem( incoming, up, 0.0f );
	const vector_t contact = { -7.5f, 3.75f, -11.5f };
	const vector_t mp = jkx::RestItem( contact, true );
	const vector_t sp = jkx::RestItem( contact, false );
	vector_t impact = { 3, 0, -4 };
	float gravity = 2.0f;
	jkx::ImpactJK3MP( jkx::LimbPhysicsJK3MP( false, false ), up, impact, gravity );
	if ( gravity != 0.0f || impact.x != 3.0f || impact.z != 2.5f ) {
		return false;
	}
	return rebound.x == 6 && rebound.y == 2 && rebound.z == 40 && launched.LengthSqr( ) == 0 &&
		   mp.x == -7 && mp.y == 3 && mp.z == -10 && ( sp - contact ).LengthSqr( ) == 0;
}
