// Copyright (C) 2026 JKX
#include "Eligibility.h"
#include "Heal.h"
#include "Persistence.h"
#include "Stats.h"
#include "../../jk3sp/force/Reserve.h"

// WP_ForcePowerStart credits the local player's activation, never each
// reserve debit, maintenance tick or restore of the running effect.
void jkx::RecordPower( idActor &actor, const char *name, bool movementJump ) {
	if ( CountsForceUseSP( gameLocal.CampaignTitle( ), &actor == gameLocal.GetLocalPlayer( ), movementJump ) ) {
		const idStr key = idStr( "forceUsed_" ) + name;
		actor.spawnArgs.SetInt( key, actor.spawnArgs.GetInt( key ) + 1 );
	}
}

static int ForceMaximumSP( const idEntity &actor ) {
	return jkx::CampaignReserveSP( jkx::AcademyForce( actor ), actor.spawnArgs.GetInt( "forcePowerMax" ) );
}

static int CampaignForcePower( const idEntity &actor ) {
	return GetForcePower( actor.spawnArgs, ForceMaximumSP( actor ) );
}

// Pickups, level transfers and regeneration use the signed reserve. The
// spendable amount returned to powers and the HUD cannot go below zero.
static int CampaignForceBalanceSP( const idEntity &actor ) {
	return actor.spawnArgs.GetInt( "forcePower", "100" );
}

// Console and held selection retain the seven Outcast slots and the non-cycling jump binding.
static constexpr int firstAcademyBinding = JK2_SELECTABLE_FORCE_COUNT + 1;

static int CampaignBinding( const idPlayer &player, const char *name ) {
	const int shared = jkx::FindForceBinding( name, true );
	if ( shared < 0 && jkx::AcademyForce( player ) ) {
		for ( int i = 0; i < int( jkx::campaignPower_t::Count ); ++i ) {
			if ( !idStr::Icmp( name, jkx::campaignPowers[ i ].name ) ) {
				return firstAcademyBinding + i;
			}
		}
	}
	return shared;
}

// Keep the balance sampled by the action. Target callbacks can run between
// the affordability check and the debit. Neither campaign sets a recovery
// penalty here. Drain explicitly delays recovery for both participants.
static void SpendForcePower( idDict &args, int remaining ) {
	args.SetInt( "forcePower", Max( 0, remaining ) );
}

static int ForceHealAmount( const idPlayer &player ) {
	return jkx::AcademyForce( player ) ? jkx::HealAmountJK3( g_skill.GetInteger( ) ) : 1;
}

static int RegenerateForce( idPlayer &player ) {
	idDict &args = player.spawnArgs;
	if ( !gameLocal.isNewFrame || player.health <= 0 || gameLocal.time <= GetForcePowerRegenDebounceTime( args ) ) {
		return CampaignForcePower( player );
	}
	const bool academy = jkx::AcademyForce( player );
	const bool active  = jkx::SpeedActive( gameLocal.time, args.GetInt( "force_speed_until" ) ) ||
						 args.GetInt( "force_grip_target" ) || args.GetInt( "force_heal_remaining" ) ||
						 args.GetInt( "force_lightning_until" ) > gameLocal.time ||
						 ( args.GetBool( "jump_extend" ) && args.GetBool( "jump_played_cue" ) ) ||
						 ( academy && jkx::UsingCampaignPower( player ) );
	const bool pose	   = academy && jkx::ForceUsingSaberAnimJK3(
										player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
	if ( !jkx::ForceRegenDueSP( gameLocal.time, GetForcePowerRegenDebounceTime( args ), active,
								jkxWeaponSaber::UsingForceInFlight( player ), academy, pose ) ) {
		return CampaignForcePower( player );
	}
	const int energy  = CampaignForceBalanceSP( player );
	const int maximum = ForceMaximumSP( player );
	if ( energy < maximum ) {
		const int balance =
			academy ? jkx::ForceRegenBalanceJK3( energy, maximum, args.GetInt( "forceRegenAmount" ) ) : energy + 1;
		args.SetInt( "forcePower", balance );
	}
	const bool tired = academy && args.GetInt( "force_rage_recovery" ) >= gameLocal.time;
	const int  interval =
		academy ? jkx::ForceRegenIntervalJK3( args.GetInt( "forceRegenRate" ), tired ) : JK2_FORCE_RECOVERY_STEP;
	args.SetInt( "force_regen_at", gameLocal.time + interval );
	return CampaignForcePower( player );
}
