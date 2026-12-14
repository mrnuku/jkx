// Academy AI_Jedi.cpp Jedi_CombatDistance. Caller handles scripts, locks and enemy validity.
static bool JediForceJK3( jkxJedi &self, idActor &target, float reach, const idVec3 &forward ) {
	idDict	 &args = self.spawnArgs;
	const int now  = gameLocal.time;
	if ( args.GetInt( "draining" ) > now || args.GetInt( "force_heal_remaining" ) > 0 ||
		 jkx::ActiveRank( self, jkx::campaignPower_t::Drain ) || args.GetInt( "force_stand_until" ) > now ) {
		return true;
	}
	const int maximum = args.GetInt( "health", "100" );
	if ( self.health * 4 >= maximum * 3 || args.GetInt( "forcePower", "100" ) < 20 ) {
		return false;
	}
	const int rank = idMath::ClampInt( 0, 3, args.GetInt( "force_drain_level" ) );
	if ( rank && reach <= 256 && args.GetInt( "force_drain_ready" ) <= now ) {
		const bool close  = reach <= 64;
		const bool choose = close ? !JediRandomInt( 11 ) : JediRandomInt( rank + 1 ) > 1 && JediRandomInt( 2 );
		if ( choose && forward * ( target.GetEyePosition( ) - self.GetEyePosition( ) ).ToNormal( ) > 0.2f ) {
			const int duration =
				close ? 3000 : 1000 + JediRandomInt( 2001 + 500 * idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) );
			args.SetInt( "draining", now + duration );
			args.SetInt( "attackDelay", now + duration );
			return true;
		}
	}
	if ( reach <= 256 || args.GetInt( "aggression", "3" ) >= JediRandomInt( 21 ) || JediRandomInt( 3 ) ) {
		return false;
	}
	if ( target.IsType( idPlayer::Type ) && !jkx::ForceClass( self, "kyle" ) &&
		 ( BossCharacterJK3( self ) || jkx::ForceClass( self, "shadowtrooper" ) ) &&
		 JediRandomInt( 4 - idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) ) ) {
		return false;
	}
	if ( args.GetInt( "force_heal_level" ) && JediRandomInt( 2 ) ) {
		args.SetInt( "force_heal_remaining", 25 );
		args.SetInt( "force_heal_next", now );
		return true;
	}
	const jkx::campaignPower_t choices[] = { jkx::campaignPower_t::Protect, jkx::campaignPower_t::Absorb,
											 jkx::campaignPower_t::Rage };
	for ( const jkx::campaignPower_t power : choices ) {
		if ( args.GetInt( jkx::campaignPowers[ int( power ) ].level ) && !jkx::ActiveRank( self, power ) &&
			 JediRandomInt( 2 ) ) {
			return jkx::ForcePowerStartJK3( self, power );
		}
	}
	return false;
}

static void UpdateJediForceJK3( jkxJedi &self, const idVec3 &forward, bool allowed ) {
	idDict	 &args = self.spawnArgs;
	const int now  = gameLocal.time;
	jkx::ForcePowersUpdateJK3( self, allowed );
	if ( !allowed || self.health <= 0 ) {
		args.Delete( "draining" );
		args.Delete( "force_heal_remaining" );
		return;
	}
	const int remaining = args.GetInt( "force_heal_remaining" );
	if ( remaining > 0 && now >= args.GetInt( "force_heal_next" ) ) {
		const int maximum = args.GetInt( "health", "100" );
		if ( self.health < maximum ) {
			++self.health;
		}
		args.SetInt( "force_heal_remaining", self.health >= maximum ? 0 : remaining - 1 );
		args.SetInt( "force_heal_next", now + ( args.GetInt( "force_heal_level" ) > 2 ? 50 : 200 ) );
	}
	if ( !self.GetEnemy( ) || self.GetEnemy( )->health <= 0 ) {
		args.Delete( "draining" );
		jkx::ForcePowerStopJK3( self, jkx::campaignPower_t::Drain );
	} else if ( !jkx::ForceDrainJK3( self, forward, args.GetInt( "draining" ) > now ) &&
				args.GetInt( "draining" ) > now ) {
		args.Delete( "draining" );
		args.Delete( "attackDelay" );
	}
}
