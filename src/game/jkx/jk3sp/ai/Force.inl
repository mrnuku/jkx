#include "../../sp/force/Heal.h"

void jkxJedi::RageJK3( ) {
	// Jedi_Rage changes intent before ForceRage checks recovery and cost.
	Aggression( jkx::JediRageDelta( spawnArgs.GetInt( "aggression", "3" ), JediRandomInt( 5 ) ) );
	jkx::JediRageTimers( spawnArgs, gameLocal.time );
	jkx::ForcePowerStartJK3( *this, jkx::campaignPower_t::Rage );
}

void jkxJedi::RageStopJK3( ) {
	// Raven backs off both on natural expiry and when a defense replaces Rage.
	spawnArgs.SetInt( "roamTime", gameLocal.time );
	Aggression( jkx::JediRageStopDelta( JediRandomInt( 6 ) ) );
}

static bool JediHealBusyJK3( jkxJedi &self, bool weaponBusy ) {
	return jkx::HealBusySP( true, jkx::HasEquippedSaber( self ),
							weaponBusy || self.spawnArgs.GetInt( "force_weapon_until" ) > gameLocal.time,
							self.GetPainDebounceTime( ), gameLocal.time );
}

static void JediHealJK3( jkxJedi &self, bool weaponBusy ) {
	idDict	 &args = self.spawnArgs;
	const int now  = gameLocal.time;
	if ( args.GetInt( "forcePower", "100" ) < 20 || jkx::ForceStartBlockedSP( self ) ||
		 JediHealBusyJK3( self, weaponBusy ) ) {
		return;
	}
	args.SetInt( "force_heal_remaining", 25 );
	if ( args.GetInt( "force_heal_level" ) == 1 ) {
		self.HeldMoves( ).Reset( );
		self.SetSaberActive( false );
		idAnimator &rig	 = *self.GetAnimator( );
		const int	anim = rig.GetAnim( "BOTH_FORCEHEAL_START" );
		if ( anim ) {
			rig.PlayAnim( ANIMCHANNEL_TORSO, anim, now, 0 );
			rig.PlayAnim( ANIMCHANNEL_LEGS, anim, now, 0 );
		}
	}
}

// Academy AI_Jedi.cpp Jedi_CombatDistance. Caller handles scripts, locks and enemy validity.
bool jkxJedi::JediForceJK3( idActor &target, float reach ) {
	const int now = gameLocal.time;
	if ( spawnArgs.GetInt( "draining" ) > now || jkx::ActiveRank( *this, jkx::campaignPower_t::Drain ) ||
		 spawnArgs.GetInt( "force_stand_until" ) > now ) {
		return true;
	}
	// The long-range choices share one aggression roll and one boss
	// exception. Tavion spends that opportunity even with no charges left.
	if ( reach <= 256 || spawnArgs.GetInt( "aggression", "3" ) >= JediRandomInt( 21 ) ||
		 health * 4 >= spawnArgs.GetInt( "max_health", "100" ) * 3 || JediRandomInt( 3 ) ) {
		return false;
	}
	if ( target.IsType( idPlayer::Type ) && !jkx::ForceClass( *this, "kyle" ) &&
		 ( BossCharacterJK3( *this ) || IsShadowtrooper( ) ) &&
		 JediRandomInt( 4 - idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) ) ) {
		return false;
	}
	if ( spawnArgs.GetBool( "sithSword" ) && hilt.GetEntity( ) ) {
		const int charges = spawnArgs.GetInt( "swordCharges" );
		if ( charges > 0 && now >= spawnArgs.GetInt( "rechargeDebounce" ) &&
			 StartSpecialJK3( "BOTH_TAVION_SWORDPOWER", "sound/jk3/duelist_recharge.wav", 0 ) ) {
			spawnArgs.SetInt( "swordCharges", charges - 1 );
			spawnArgs.SetInt( "swordInvincibleUntil", phaseEnd + 10000 );
			spawnArgs.SetInt( "rechargeDebounce", phaseEnd + 20000 + JediRandomInt( 10001 ) );
		}
		return true;
	}
	if ( spawnArgs.GetInt( "force_heal_level" ) && !spawnArgs.GetInt( "force_heal_remaining" ) && JediRandomInt( 2 ) ) {
		JediHealJK3( *this, WeaponBusy( ) );
		return true;
	}
	const jkx::campaignPower_t choices[] = { jkx::campaignPower_t::Protect, jkx::campaignPower_t::Absorb,
											 jkx::campaignPower_t::Rage };
	for ( const jkx::campaignPower_t power : choices ) {
		if ( spawnArgs.GetInt( jkx::campaignPowers[ int( power ) ].level ) && !jkx::ActiveRank( *this, power ) &&
			 JediRandomInt( 2 ) ) {
			if ( power == jkx::campaignPower_t::Rage ) {
				RageJK3( );
			} else {
				jkx::ForcePowerStartJK3( *this, power );
			}
			return true;
		}
	}
	return false;
}

static void UpdateJediForceJK3( jkxJedi &self, const idVec3 &forward, bool allowed, bool weaponBusy ) {
	idDict	 &args = self.spawnArgs;
	const int now  = gameLocal.time;
	jkx::ForcePowersUpdateJK3( self, allowed );
	// Saber locks reserve the animation channels but do not switch off
	// timed defensive powers that were already running.
	if ( allowed && jkxSaberMoveController::IsPaired( &self ) ) {
		jkx::ForcePowerStopJK3( self, jkx::campaignPower_t::Drain );
		allowed = false;
	}
	if ( !allowed || self.health <= 0 ) {
		args.Delete( "draining" );
		args.Delete( "force_heal_remaining" );
		return;
	}
	const int remaining = args.GetInt( "force_heal_remaining" );
	if ( remaining > 0 ) {
		const int  rank = args.GetInt( "force_heal_level" );
		const bool moving =
			args.GetInt( "duel_forwardmove" ) || args.GetInt( "duel_rightmove" ) || args.GetBool( "duelJumping" );
		const jkx::healStepSP_t step =
			jkx::HealStepSP( rank, JediHealBusyJK3( self, weaponBusy ), moving, now, args.GetInt( "force_heal_next" ),
							 args.GetInt( "forcePower", "100" ) >= 4 );
		const int maximum = args.GetInt( "max_health", "100" );
		if ( self.health >= maximum || step == jkx::healStepSP_t::Stop ) {
			args.Delete( "force_heal_remaining" );
		} else if ( step == jkx::healStepSP_t::Heal ) {
			// NPCs must afford the pulse but WP_ForcePowerDrain exempts them.
			++self.health;
			args.SetInt( "force_heal_remaining", self.health >= maximum ? 0 : remaining - 1 );
			args.SetInt( "force_heal_next", now + jkx::HealIntervalSP( rank ) );
		}
		if ( !args.GetInt( "force_heal_remaining" ) && rank == 1 ) {
			self.HeldMoves( ).Reset( );
			idAnimator &rig	  = *self.GetAnimator( );
			const int	start = rig.GetAnim( "BOTH_FORCEHEAL_START" );
			const int	stop  = rig.GetAnim( "BOTH_FORCEHEAL_STOP" );
			if ( start && stop ) {
				if ( rig.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == start ) {
					rig.PlayAnim( ANIMCHANNEL_TORSO, stop, now, 0 );
				}
				if ( rig.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) == start ) {
					rig.PlayAnim( ANIMCHANNEL_LEGS, stop, now, 0 );
				}
			}
		}
	}
	if ( !self.GetEnemy( ) || self.GetEnemy( )->health <= 0 ) {
		args.Delete( "draining" );
		jkx::ForcePowerStopJK3( self, jkx::campaignPower_t::Drain );
	} else {
		// CombatDistance notices a refused or interrupted Drain and applies
		// its randomized recovery on the next AI decision, not every frame.
		jkx::ForceDrainJK3( self, forward, args.GetInt( "draining" ) > now );
	}
}
