// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Infantry.h"
#include "src/game/jkx/jk3mp/ai/ActorState.h"
#include "src/game/jkx/jk3mp/ai/Squad.h"

namespace {
constexpr bool InfantryRageIntervalsJK3MP( ) {
	jkx::enhancementMP_t state;
	if ( jkx::InfantryWeaponUntilJK3MP( 0, 400, state ) != 400 ) {
		return false;
	}
	state.rageUntil	   = 100;
	state.rageRecovery = 200;
	return jkx::InfantryWeaponUntilJK3MP( 100, 401, state ) == 400 &&
		   jkx::InfantryWeaponUntilJK3MP( 101, 401, state ) == 702 &&
		   jkx::InfantryWeaponUntilJK3MP( 200, 401, state ) == 601;
}

static_assert( InfantryRageIntervalsJK3MP( ) );


static_assert( jkx::InfantryRequestJK3MP( true, true, 100, 100, false ) == jkx::infantryRequest_t::Attack );
static_assert( jkx::InfantryRequestJK3MP( false, true, 100, 100, false ) == jkx::infantryRequest_t::None );
static_assert( jkx::InfantryRequestJK3MP( true, false, 99, 100, false ) == jkx::infantryRequest_t::None );
static_assert( jkx::InfantryRequestJK3MP( true, false, 100, 100, true ) == jkx::infantryRequest_t::Suppressed );

static_assert( jkx::RequestSaberJK3MP( true, false, true, true, true, true ) );
static_assert( !jkx::RequestSaberJK3MP( true, false, false, false, false, false ) );
static_assert( !jkx::RequestSaberJK3MP( true, true, false, true, false, false ) );

static_assert( jkx::InfantryWeaponJK3MP( jkx::weapon_t::WP_BLASTER_PISTOL ) );
static_assert( jkx::InfantryWeaponJK3MP( jkx::weapon_t::WP_BLASTER ) );
static_assert( !jkx::InfantryWeaponJK3MP( jkx::weapon_t::WP_SABER ) );
static_assert( !jkx::InfantryWeaponJK3MP( jkx::weapon_t::WP_NONE ) );
static_assert( jkx::InfantryWeaponJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER ) );
static_assert( jkx::InfantryAttackClipJK3MP( jkx::weapon_t::WP_BLASTER_PISTOL, true )[ 11 ] == '2' );
static_assert( jkx::InfantryAttackClipJK3MP( jkx::weapon_t::WP_BRYAR_PISTOL, false )[ 11 ] == '2' );
static_assert( jkx::InfantryAttackClipJK3MP( jkx::weapon_t::WP_BLASTER, true )[ 11 ] == '3' );
static_assert( jkx::InfantryAttackClipJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER, false )[ 11 ] == '3' );
static_assert( jkx::InfantryAttackClipJK3MP( jkx::weapon_t::WP_DISRUPTOR, false )[ 11 ] == '3' );
static_assert( jkx::InfantryAttackClipJK3MP( jkx::weapon_t::WP_DISRUPTOR, true )[ 11 ] == '4' );
static_assert( jkx::InfantryAttackClipJK3MP( jkx::weapon_t::WP_THERMAL, true )[ 5 ] == 'T' );
static_assert( jkx::InfantryRocketUnsafeJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER, 128 * 128 - 1 ) );
static_assert( !jkx::InfantryRocketUnsafeJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER, 128 * 128 ) );
static_assert( !jkx::InfantryRocketUnsafeJK3MP( jkx::weapon_t::WP_BLASTER, 1 ) );
static_assert( jkx::InfantryGuideJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER, false, 2 ) );
static_assert( !jkx::InfantryGuideJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER, true, 2 ) );
static_assert( !jkx::InfantryGuideJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER, false, 1 ) );
static_assert( jkx::GuidedAttemptDelayJK3MP( false, 0 ) == 1000 &&
			   jkx::GuidedAttemptDelayJK3MP( false, 1500 ) == 2500 );
static_assert( jkx::GuidedAttemptDelayJK3MP( true, 0 ) == 500 && jkx::GuidedAttemptDelayJK3MP( true, 1000 ) == 1500 );
static_assert( jkx::RocketRecoveryJK3MP( false, false, 0 ) == 0 && jkx::RocketRecoveryJK3MP( true, false, 0 ) == 0 );
static_assert( jkx::RocketRecoveryJK3MP( false, true, 0 ) == 3000 &&
			   jkx::RocketRecoveryJK3MP( false, true, 2000 ) == 5000 );
static_assert( jkx::RocketRecoveryJK3MP( true, true, 0 ) == 500 &&
			   jkx::RocketRecoveryJK3MP( true, true, 500 ) == 1000 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER, false, 0 ).spacing == 2500 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER, false, 1 ).spacing == 2000 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER, true, 2 ).spacing == 1500 );
static_assert( jkx::InfantryCloseJK3MP( false, false, 39 * 39 ) );
static_assert( !jkx::InfantryCloseJK3MP( false, false, 40 * 40 ) );
static_assert( jkx::InfantryCloseJK3MP( false, true, 99 * 99 ) );
static_assert( !jkx::InfantryCloseJK3MP( false, true, 100 * 100 ) );
static_assert( !jkx::InfantryCloseJK3MP( true, true, 10 * 10 ) );
static_assert( jkx::InfantryVisibleJK3MP( 1024 * 1024, 512 ) );
static_assert( !jkx::InfantryVisibleJK3MP( 1025 * 1025, 512 ) );
static_assert( jkx::InfantryVisibleJK3MP( 1300 * 1300, 1300 ) );
// Only a fully deployed saber extends the immediate wake radius.
static_assert( jkx::InfantryBladeJK3MP( true, false, 0, 0, 0, 0 ) );
static_assert( !jkx::InfantryBladeJK3MP( false, false, 0, 0, 0, 0 ) );
static_assert( !jkx::InfantryBladeJK3MP( true, true, 0, 0, 0, 0 ) );
static_assert( !jkx::InfantryBladeJK3MP( true, false, 1, 0, 0, 0 ) );
static_assert( !jkx::InfantryBladeJK3MP( true, false, 0, 11, 1, 0 ) );
static_assert( jkx::InfantryBladeJK3MP( true, false, 0, 11, 3, 0 ) );
static_assert( !jkx::InfantryBladeJK3MP( true, false, 0, 0x21, 1, 0 ) );
static_assert( jkx::InfantryBladeJK3MP( true, false, 0, 0x21, 1, 1 ) );
static_assert( jkx::InfantryRecordSightJK3MP( true, true, 30 * 30, 512 ) );
static_assert( !jkx::InfantryRecordSightJK3MP( false, true, 512 * 512, 1024 ) );
static_assert( !jkx::InfantryRecordSightJK3MP( false, false, 76 * 76, 512 ) );
static_assert( jkx::InfantryRecordSightJK3MP( false, false, 77 * 77, 512 ) );
static_assert( !jkx::InfantryRecordSightJK3MP( false, false, 149 * 149, 2000 ) );
static_assert( jkx::InfantryRecordSightJK3MP( false, false, 150 * 150, 2000 ) );
static_assert( !jkx::InfantryAlternateJK3MP( jkx::weapon_t::WP_FLECHETTE, true, 127 * 127 ) );
static_assert( jkx::InfantryAlternateJK3MP( jkx::weapon_t::WP_REPEATER, true, 128 * 128 ) );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_REPEATER, false, 1 ).minimum == 3 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_REPEATER, false, 1 ).maximum == 10 );
static_assert( jkx::InfantryBurstLeftJK3MP( { 3, 10, 1000 }, 0, 7 ) == 10 );
static_assert( jkx::InfantryBurstLeftJK3MP( { 3, 10, 1000 }, 3, 0 ) == 2 );
static_assert( jkx::InfantryBurstLeftJK3MP( { 3, 10, 1000 }, 1, 0 ) == 0 );
static_assert( jkx::InfantryBurstLeftJK3MP( { 0, 0, 1000 }, 2, 0 ) == 0 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_BLASTER, false, 1 ).spacing == 750 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_BLASTER, true, 0 ).spacing == 1500 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_FLECHETTE, false, 2 ).spacing == 1000 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_SABER, false, 1 ).spacing == 0 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_BOWCASTER, false, 2 ).spacing == 500 );
static_assert( jkx::ArenaShotTimingJK3MP( { 3, 20, 750 }, 0, 17, 1000 ).count == 20 );
static_assert( jkx::ArenaShotTimingJK3MP( { 3, 20, 750 }, 2, 0, 1000 ).shotTime == 1000 );
static_assert( jkx::ArenaShotTimingJK3MP( { 3, 20, 750 }, 2, 0, 1000 ).attackDebounceTime == 1750 );
static_assert( jkx::ArenaShotTimingJK3MP( { 3, 20, 750 }, 1, 0, 1000 ).shotTime == 1750 );
static_assert( jkx::InfantryClearJK3MP( false, false, true, false, 39 ) );
static_assert( !jkx::InfantryClearJK3MP( false, false, true, false, 40 ) );
static_assert( jkx::InfantryClearJK3MP( false, false, true, true, 40 ) );
// SquadOrdersJK3MP uses the group's last clear shot for approach. A direct
// scout stops when its own trace clears, even through a fragile obstruction.
static_assert( !jkx::ApproachEnemyJK3MP( 5000, true ) && jkx::ApproachEnemyJK3MP( 5001, true ) );
static_assert( !jkx::ApproachEnemyJK3MP( 5001, false ) );
static_assert( jkx::ArrivedJK3MP( false, false, true, jkx::InfantryClearJK3MP( false, false, true, false, 39 ), 0 ) );
static_assert( !jkx::ArrivedJK3MP( false, false, true, jkx::InfantryClearJK3MP( false, false, true, false, 40 ), 0 ) );
// A scripted squadmate cannot take the goal from a blocked scout.
static_assert( jkx::HoldPositionJK3MP( false, true, jkx::PassSquadGoalJK3MP( true, true, true, true ) ) );
static_assert( !jkx::HoldPositionJK3MP( false, true, jkx::PassSquadGoalJK3MP( true, false, true, true ) ) );
static_assert( jkx::InfantrySpreadJK3MP( jkx::weapon_t::WP_FLECHETTE, 0, 0 ) == 0 );
static_assert( jkx::InfantrySpreadJK3MP( jkx::weapon_t::WP_FLECHETTE, 1, 0 ) == 4 );
static_assert( jkx::InfantrySpreadJK3MP( jkx::weapon_t::WP_REPEATER, 0, 1.4f ) == 1.4f );
static_assert( jkx::InfantryGrenadeJK3MP( jkx::weapon_t::WP_FLECHETTE, true ) );
static_assert( !jkx::InfantryGrenadeJK3MP( jkx::weapon_t::WP_FLECHETTE, false ) );
static_assert( !jkx::InfantryGrenadeJK3MP( jkx::weapon_t::WP_REPEATER, true ) );
static_assert( !jkx::InfantryGrenadeJK3MP( jkx::weapon_t::WP_FLECHETTE,
										   jkx::InfantryAlternateJK3MP( jkx::weapon_t::WP_FLECHETTE, true,
																		128 * 128 - 1 ) ) );
static_assert( jkx::InfantryGrenadeJK3MP( jkx::weapon_t::WP_FLECHETTE,
										  jkx::InfantryAlternateJK3MP( jkx::weapon_t::WP_FLECHETTE, true,
																	   128 * 128 ) ) );

} // namespace

static_assert( jkx::SaberIgnitionJK3MP( true, true, 201, true ) == jkx::ignitionJK3MP_t::Ignite );
static_assert( jkx::SaberIgnitionJK3MP( false, true, 201, true ) == jkx::ignitionJK3MP_t::CancelTaunt );
static_assert( jkx::SaberIgnitionJK3MP( false, true, 200, true ) == jkx::ignitionJK3MP_t::Reject );
static_assert( jkx::SaberIgnitionJK3MP( false, false, 201, false ) == jkx::ignitionJK3MP_t::Ignite );
static_assert( jkx::RequestSaberJK3MP( true, true, false, true, false, false, false ) );
static_assert( !jkx::RequestSaberJK3MP( true, true, false, true, false, false, true ) );
