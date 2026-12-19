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
// the affordability check and the debit. Grip refreshes recovery independently.
static void SpendForcePower( idDict &args, int remaining ) {
	args.SetInt( "forcePower", remaining );
	args.SetInt( "force_regen_at", gameLocal.time + JK2_FORCE_RECOVERY_DELAY );
}

static int ForceHealAmount( const idPlayer &player ) {
	return jkx::AcademyForce( player ) ? jkx::HealAmountJK3( g_skill.GetInteger( ) ) : 1;
}

static int RegenerateForce( idPlayer &player ) {
	idDict &args   = player.spawnArgs;
	int		energy = GetForcePower( args );
	if ( !gameLocal.isNewFrame || player.health <= 0 || gameLocal.time <= GetForcePowerRegenDebounceTime( args ) ||
		 jkx::PlayerForceTimeScale( player ) != 1.0f || jkxWeaponSaber::UsingForceInFlight( player ) ) {
		return energy;
	}
	const bool academy = jkx::AcademyForce( player );
	if ( academy &&
		 ( jkx::UsingCampaignPower( player ) || args.GetInt( "force_grip_target" ) ||
		   args.GetInt( "force_heal_remaining" ) || args.GetInt( "force_lightning_until" ) > gameLocal.time ) ) {
		return energy;
	}
	if ( energy < JK2_FORCE_MAX_ENERGY ) {
		args.SetInt( "forcePower", ++energy );
	}
	const bool tired = academy && args.GetInt( "force_rage_recovery" ) >= gameLocal.time;
	args.SetInt( "force_regen_at", gameLocal.time + JK2_FORCE_RECOVERY_STEP * ( tired ? 2 : 1 ) );
	return energy;
}
