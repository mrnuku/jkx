// Copyright (C) 2026 JKX
#include "../../mp/ForceDefense.h"

int jkxNPC::JediDefendDamageJK3MP( int damage, const idEntity &attacker, const idEntity &inflictor ) {
	int energy = spawnArgs.GetInt( "forcePower", "100" );
	if ( spawnArgs.GetBool( "force_protect" ) && energy > 0 ) {
		if ( spawnArgs.GetInt( "forcePowerSoundDebounce" ) < gameLocal.time ) {
			const char *cue = spawnArgs.GetString( "snd_protecthit", "jkx/jk2/force/protecthit" );
			StartSoundShader( declManager->FindSound( cue ), SND_CHANNEL_ANY, 0, true, NULL );
			spawnArgs.SetInt( "forcePowerSoundDebounce", gameLocal.time + 400 );
		}
		damage = jkx::ProtectDamageMP( damage, spawnArgs.GetInt( "force_protect_level" ), false, energy );
		spawnArgs.SetInt( "forcePower", energy );
	}
	if ( spawnArgs.GetBool( "force_rage" ) ) {
		// NPCs have a client in codemp. World damage receives only the
		// initial halving and can still kill a raging actor.
		const bool client = attacker.IsType( idPlayer::Type ) || attacker.IsType( jkxNPC::Type ) ||
							inflictor.IsType( idPlayer::Type ) || inflictor.IsType( jkxNPC::Type );
		damage			  = jkx::RageHealthDamageMP( damage, spawnArgs.GetInt( "force_rage_level" ), health, client );
	}
	return damage;
}

void jkxNPC::JediRageJK3MP( ) {
	const int aggression = spawnArgs.GetInt( "aggression", "3" );
	const int delta		 = jkx::JediRageDelta( aggression, JediRandomJK3MP( 5 ) );
	spawnArgs.SetInt( "aggression", jkx::JediClampAggression( aggression + delta,
															  jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player,
															  jkx::ForceClass( *this, "desann" ) ) );
	jkx::JediRageTimers( spawnArgs, gameLocal.time );
	JediPowerStartJK3MP( "rage" );
}

bool jkxNPC::JediLongPowerJK3MP( ) {
	if ( spawnArgs.GetInt( "aggression", "3" ) >= JediRandomJK3MP( 21 ) ||
		 !jkx::JediWoundedJK3MP( health, spawnArgs.GetInt( "max_health" ) ) || JediRandomJK3MP( 3 ) ) {
		return false;
	}
	// The first selected power consumes the opportunity even if its own
	// execution check later rejects it. A rejected request still delays pursuit.
	static const char *const powers[] = { "heal", "protect", "absorb", "rage" };
	for ( const char *power : powers ) {
		if ( spawnArgs.GetInt( va( "force_%s_level", power ) ) > 0 && !spawnArgs.GetBool( va( "force_%s", power ) ) &&
			 JediRandomJK3MP( 2 ) ) {
			if ( !idStr::Cmp( power, "rage" ) ) {
				JediRageJK3MP( );
			} else {
				JediPowerStartJK3MP( power );
			}
			return true;
		}
	}
	return false;
}

void jkxNPC::JediMatchSpeedJK3MP( idEntity &target ) {
	// Even in multiplayer, Raven tests the enemy's entity number for zero.
	const bool playerSpeed = target.entityNumber == 0 && target.IsType( jkxMultiplayerPlayer::Type ) &&
							 static_cast<jkxMultiplayerPlayer &>( target ).ForceSpeedActive( gameLocal.time );
	if ( jkx::JediMatchSpeedJK3MP( JediRandomJK3MP, spawnArgs.GetInt( "rank" ), g_npcspskill.GetInteger( ),
								   jkx::ForceClass( *this, "tavion" ), jkx::ForceClass( *this, "desann" ), playerSpeed,
								   spawnArgs.GetBool( "force_speed" ) ) ) {
		JediPowerStartJK3MP( "speed" );
	}
}

void jkxNPC::JediGripJK3MP( ) {
	const int	now = gameLocal.time;
	const idStr key = va( "jediSpeechDebounceTime%d_%d", GetInstance( ), int( jkx::ArenaNPCSide( *this ) ) );
	const int	event =
		jk2::JediGripTaunt( JediRandomJK3MP, now, spawnArgs.GetInt( "chatter" ),
							spawnArgs.GetInt( "blockedSpeechDebounceTime" ), gameLocal.world->spawnArgs.GetInt( key ) );
	if ( event ) {
		AddVoiceEventJK3MP( "snd_taunt", event, 3000 );
		spawnArgs.SetInt( "blockedSpeechDebounceTime", now + 3000 );
		gameLocal.world->spawnArgs.SetInt( key, now + 3000 );
		spawnArgs.SetInt( "chatter", now + 3000 );
	}
	spawnArgs.SetInt( "gripping", now + 3000 );
	spawnArgs.SetInt( "attackDelay", now + 3000 );
}

bool jkxNPC::JediHandPowerJK3MP( int reach ) {
	const int now = gameLocal.time;
	if ( JediPowerAvailableJK3MP( "pull" ) && !JediRandomJK3MP( 3 ) ) {
		JediPowerStartJK3MP( "pull" );
		spawnArgs.SetInt( "duck", now + reach * 3 );
		if ( JediRandomJK3MP( 2 ) ) {
			jediAttackJK3MP = true;
		}
	} else if ( JediPowerAvailableJK3MP( "lightning" ) && JediRandomJK3MP( 2 ) ) {
		JediPowerStartJK3MP( "lightning" );
		if ( spawnArgs.GetInt( "force_lightning_level" ) > 1 ) {
			const int until = now + 1000 + JediRandomJK3MP( 2001 + g_npcspskill.GetInteger( ) * 500 );
			spawnArgs.SetInt( "weaponUntil", until );
			spawnArgs.SetInt( "holdLightning", until );
		}
		spawnArgs.SetInt( "attackDelay", Max( now, spawnArgs.GetInt( "weaponUntil" ) ) );
	} else if ( JediPowerAvailableJK3MP( "grip" ) ) {
		// Academy MP disables the mid-range Drain branch. Its two close
		// Drain opportunities are still active in Jedi_CombatDistance.
		JediGripJK3MP( );
	} else {
		return false;
	}
	return true;
}

bool jkxNPC::JediPowerHoldJK3MP( ) {
	const int now = gameLocal.time;
	if ( jkx::JediPowerHeldJK3MP( spawnArgs.GetBool( "force_grip" ), spawnArgs.GetInt( "force_grip_level" ) ) ) {
		return true;
	}
	if ( !jkx::TimerDone( spawnArgs, "gripping", now ) ) {
		spawnArgs.Delete( "gripping" );
		spawnArgs.SetInt( "attackDelay", now + JediRandomJK3MP( 1001 ) );
	}
	if ( jkx::JediPowerHeldJK3MP( spawnArgs.GetBool( "force_drain" ), spawnArgs.GetInt( "force_drain_level" ) ) ) {
		return true;
	}
	if ( !jkx::TimerDone( spawnArgs, "draining", now ) ) {
		spawnArgs.Delete( "draining" );
		spawnArgs.SetInt( "attackDelay", now + JediRandomJK3MP( 1001 ) );
	}
	return false;
}

void jkxNPC::JediApplyPowersJK3MP( ) {
	// TimersApply runs after saber evasion has had a chance to cancel
	// queued channels. The power owner advances active channels each frame.
	const int now = gameLocal.time;
	if ( !jkx::TimerDone( spawnArgs, "gripping", now ) && !spawnArgs.GetBool( "force_grip" ) ) {
		JediPowerStartJK3MP( "grip" );
	}
	if ( !jkx::TimerDone( spawnArgs, "draining", now ) && !spawnArgs.GetBool( "force_drain" ) ) {
		JediPowerStartJK3MP( "drain" );
	}
	if ( !jkx::TimerDone( spawnArgs, "holdLightning", now ) && !spawnArgs.GetBool( "force_lightning" ) ) {
		JediPowerStartJK3MP( "lightning" );
	}
}

jkx::jediStepMP_t jkxNPC::JediCombatDistanceJK3MP( idEntity &target, int reach, bool enemyGrounded ) {
	using step_t = jkx::jediStepMP_t;
	if ( JediPowerHoldJK3MP( ) ) {
		return step_t::Hold;
	}
	const int			  now		 = gameLocal.time;
	const int			  aggression = spawnArgs.GetInt( "aggression", "3" );
	const int			  maximum	 = spawnArgs.GetInt( "max_health" );
	const bool			  wounded	 = jkx::JediWoundedJK3MP( health, maximum );
	const bool			  dontFire	 = spawnArgs.GetBool( "dontFire" );
	const bool			  actor		 = target.IsType( idActor::Type );
	const bool			  yoda		 = !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "Yoda" );
	const bool			  throwReady = !spawnArgs.GetBool( "force_speed" ) && !spawnArgs.GetBool( "saberInWater" );
	const jk2::jediRank_t rank		 = static_cast<jk2::jediRank_t>( spawnArgs.GetInt( "rank" ) );
	const bool			  parryDone	 = jkx::TimerDone( spawnArgs, "parryTime", now );
	idVec3				  toward	 = jkx::ArenaSenseOrigin( target ) - jkx::OutcastActorOrigin( *this );
	toward.z						 = 0;
	toward.Normalize( );
	const bool front = toward * viewAxis[ 0 ] > 0.2f;
	step_t	   step	 = step_t::Hold;
	if ( jkx::JediFlyingBladeJK3MP( spawnArgs ) &&
		 !jkx::SaberInBrokenParry( static_cast<jkx::saberMoveName_t>( spawnArgs.GetInt( "saberMove" ) ) ) ) {
		const float blade = spawnArgs.GetFloat( "saberEntityDist" );
		step			  = jkx::JediFlightStepJK3MP( reach, blade );
		jediAltAttackJK3MP =
			throwReady && spawnArgs.GetBool( "saberLeaving" ) && spawnArgs.GetInt( "force_saberthrow_level" ) > 1;
	} else if ( !jkx::TimerDone( spawnArgs, "taunting", now ) ) {
		step				= jkx::jediStepMP_t::Hold;
		const int remaining = spawnArgs.GetInt( "forceHandExtend" ) == jkx::handExtendJediTauntJK3MP
								  ? spawnArgs.GetInt( "forceHandExtendTime" ) - now
								  : 0;
		if ( !jkx::JediFlyingBladeJK3MP( spawnArgs ) && jkx::JediTauntIgniteJK3MP( reach, remaining ) ) {
			SaberActiveJK3MP( true, true );
		}
		if ( reach <= 64 ) {
			jediAttackJK3MP = true;
			spawnArgs.Delete( "taunting" );
		}
	} else if ( spawnArgs.GetInt( "lock_won_enemy" ) == gameLocal.GetSpawnId( &target ) ) {
		step = reach > 0 ? jkx::jediStepMP_t::Advance : jkx::jediStepMP_t::Hold;
		if ( !actor || jkx::JediLockLostJK3MP( reach, static_cast<idActor &>( target ).GetPainDebounceTime( ), now ) ) {
			spawnArgs.Delete( "lock_won_enemy" );
		}
		spawnArgs.Delete( "strafeLeft" );
		spawnArgs.Delete( "strafeRight" );
	} else if ( jkxWeaponFire::Equipped( target ) == jkx::weapon_t::WP_SABER &&
				target.spawnArgs.GetInt( "saberLockTime" ) > now && spawnArgs.GetInt( "saberLockTime" ) < now ) {
		step = reach < 64 ? jkx::jediStepMP_t::Retreat : jkx::jediStepMP_t::Hold;
	} else if ( reach <= 64 && ( dontFire || ( yoda && !JediRandomJK3MP( 11 ) ) ) ) {
		if ( !JediRandomJK3MP( 6 ) && front ) {
			if ( ( dontFire || wounded ) && spawnArgs.GetInt( "force_drain_level" ) &&
				 JediPowerAvailableJK3MP( "drain", 20 ) && !JediRandomJK3MP( 3 ) ) {
				spawnArgs.SetInt( "draining", now + 3000 );
				spawnArgs.SetInt( "attackDelay", now + 3000 );
				return step_t::Advance;
			}
			JediPowerStartJK3MP( "push" );
		}
		step = step_t::Retreat;
	} else if ( reach <= 64 && wounded && spawnArgs.GetInt( "force_drain_level" ) &&
				JediPowerAvailableJK3MP( "drain", 20 ) && !JediRandomJK3MP( 11 ) && front ) {
		spawnArgs.SetInt( "draining", now + 3000 );
		spawnArgs.SetInt( "attackDelay", now + 3000 );
		return step_t::Advance;
	} else if ( reach > 256 ) {
		const bool used = JediLongPowerJK3MP( );
		if ( reach > 384 ) {
			JediPursuitSpeechJK3MP( *this, target, reach, false );
		}
		if ( !used && aggression > 0 ) {
			step = step_t::Advance;
		}
	} else if ( reach > 50 ) {
		const jkxMultiplayerPlayer *player =
			target.IsType( jkxMultiplayerPlayer::Type ) ? static_cast<jkxMultiplayerPlayer *>( &target ) : NULL;
		const bool gripped = actor && ( target.spawnArgs.GetInt( "force_grip_until" ) > now ||
										( player && player->GripCrippledJK3MP( ) ) );
		// Grip only gets its extra roll against an actual throw.
		const bool throwing = player
								  ? player->HasThrownSaberJK3MP( )
								  : target.IsType( jkxNPC::Type ) &&
										jkx::HasThrownSaberJK3MP( jkx::JediFlyingBladeJK3MP( target.spawnArgs ),
																  static_cast<jkxNPC &>( target ).jediRetrieveAfter );
		const bool gripping = actor && ( player ? player->ForceGlowStateMP( ).gripUntil > player->ForceGlowTimeMP( )
												: target.spawnArgs.GetBool( "force_grip" ) );
		const bool rush		= enemyGrounded && ( parryDone || rank > jk2::RANK_LT ) && ( reach > 200 || !dontFire );
		if ( gripped ) {
			step			   = rush ? step_t::Advance : step_t::Hold;
			jediAltAttackJK3MP = rank >= jk2::RANK_LT_JG && !JediRandomJK3MP( 6 ) && throwReady;
		} else if ( jk2::JediGripThrower( JediRandomJK3MP, throwing, spawnArgs.GetInt( "weaponUntil" ) <= now,
										  JediPowerAvailableJK3MP( "grip" ), g_npcspskill.GetInteger( ), rank ) ) {
			JediGripJK3MP( );
		} else {
			const int scale = jkx::JediPowerScale( rank, yoda || jkx::ForceClass( *this, "desann" ) );
			if ( jk2::JediRangedOpportunity( JediRandomJK3MP, reach, scale, dontFire,
											 !actor || jkxWeaponFire::Equipped( target ) == jkx::weapon_t::WP_SABER,
											 yoda ) ) {
				if ( jk2::JediChooseHandPower( JediRandomJK3MP, rank ) ) {
					if ( !JediHandPowerJK3MP( reach ) ) {
						jediAltAttackJK3MP = JediPowerAvailableJK3MP( "saberthrow" ) && throwReady;
					}
				} else {
					jediAltAttackJK3MP = rank >= jk2::RANK_LT_JG && throwReady;
				}
				if ( gripping && rush ) {
					step = step_t::Advance;
				}
			} else {
				step = jkx::JediDistanceJK3MP( reach, aggression, enemyGrounded, parryDone, rank, dontFire, gripping );
			}
		}
	} else {
		step = jkx::JediDistanceJK3MP( reach, aggression, enemyGrounded, parryDone, rank, dontFire, false );
	}
	if ( jkx::JediRageCandidate( spawnArgs.GetInt( "aggression", "3" ), health, maximum, JediRandomJK3MP( 11 ) ) &&
		 !JediRandomJK3MP( 3 ) && spawnArgs.GetInt( "force_rage_level" ) && !spawnArgs.GetBool( "force_rage" ) ) {
		JediRageJK3MP( );
	}
	return step;
}
