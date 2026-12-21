#include "Eligibility.h"
#include "Heal.h"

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
	idDict &args   = player.spawnArgs;
	int		energy = GetForcePower( args );
	if ( !gameLocal.isNewFrame || player.health <= 0 || gameLocal.time <= GetForcePowerRegenDebounceTime( args ) ) {
		return energy;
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
		return energy;
	}
	if ( energy < JK2_FORCE_MAX_ENERGY ) {
		args.SetInt( "forcePower", ++energy );
	}
	const bool tired = academy && args.GetInt( "force_rage_recovery" ) >= gameLocal.time;
	args.SetInt( "force_regen_at", gameLocal.time + JK2_FORCE_RECOVERY_STEP * ( tired ? 2 : 1 ) );
	return energy;
}
