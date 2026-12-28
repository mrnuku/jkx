// Copyright (C) 2026 JKX
#include "../../sp/force/ActorTarget.h"
#include "../../sp/script/ScriptAnimation.h"
#include "Reserve.h"

namespace jkx {
static void ForceSoundJK3( idEntity &actor, const char *name ) {
	const idSoundShader *sound = declManager->FindSound( va( "sound/jk3/force_%s.wav", name ) );
	if ( sound ) {
		actor.StartSoundShader( sound, SND_CHANNEL_BODY3, 0, false, NULL );
	}
}

#include "Drain.inl"

void ForcePowerStopJK3( idActor &actor, campaignPower_t power ) {
	const campaignPowerDef_t &def  = campaignPowers[ int( power ) ];
	idDict					 &args = actor.spawnArgs;
	const int				  end  = args.GetInt( def.until );
	if ( !end ) {
		return;
	}
	if ( power == campaignPower_t::Drain ) {
		StopDrain( actor );
	}
	if ( power == campaignPower_t::Rage ) {
		args.SetInt( "force_rage_recovery", RageRecovery( gameLocal.time, end ) );
		if ( actor.IsType( jkxJedi::Type ) ) {
			static_cast<jkxJedi &>( actor ).RageStopJK3( );
		}
	}
	args.Delete( def.until );
	if ( power == campaignPower_t::Drain && actor.IsType( idPlayer::Type ) && actor.health <= 0 ) {
		args.Delete( "force_stand_until" );
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "FORCE_STOP actor=%s power=%s t=%d energy=%d\n", actor.GetName( ), def.name, gameLocal.time,
						  CampaignForcePower( actor ) );
	}
}

// Raven WP_DebounceForceDeactivateTime shortens the lockout when another
// toggle is running. Sample before publishing the new power's deadline.
static void DebounceForceDeactivateTime( idActor &actor, int now ) {
	const int delay = ForceDeactivateDelayJK3(
		SpeedActive( now, actor.spawnArgs.GetInt( "force_speed_until" ) ),
		ActiveRank( actor, campaignPower_t::Protect ) != 0, ActiveRank( actor, campaignPower_t::Absorb ) != 0,
		ActiveRank( actor, campaignPower_t::Rage ) != 0, ActiveRank( actor, campaignPower_t::Sight ) != 0 );
	actor.spawnArgs.SetInt( "force_deactivate", now + delay );
}

static void StartTimedPowerJK3( idActor &actor, campaignPower_t power, int rank ) {
	const campaignPowerDef_t &def = campaignPowers[ int( power ) ];
	actor.spawnArgs.SetInt( def.until, gameLocal.time + def.duration[ rank - 1 ] );
	ForcePowerDrain( actor, def.cost );
	jkx::RecordPower( actor, def.name );
	ForceSoundJK3( actor, power == campaignPower_t::Sight ? "see" : def.name );
}

bool ForcePowerStartJK3( idActor &actor, campaignPower_t power ) {
	idDict					 &args	 = actor.spawnArgs;
	const campaignPowerDef_t &def	 = campaignPowers[ int( power ) ];
	const int				  rank	 = args.GetInt( def.level );
	const int				  now	 = gameLocal.time;
	const bool				  player = actor.IsType( idPlayer::Type );
	if ( power == campaignPower_t::Drain || !AcademyForce( actor ) || actor.health <= 0 || rank < 1 || rank > 3 ||
		 gameLocal.inCinematic || args.GetBool( "script_player_locked" ) ) {
		return false;
	}
	if ( ActiveRank( actor, power ) ) {
		if ( player && args.GetInt( "force_deactivate" ) < now ) {
			ForcePowerStopJK3( actor, power );
		}
		return false;
	}
	static const forceActionSP_t actions[] = { forceActionSP_t::Rage, forceActionSP_t::Protect, forceActionSP_t::Absorb,
											   forceActionSP_t::Drain, forceActionSP_t::Sight };
	static_assert( sizeof( actions ) / sizeof( actions[ 0 ] ) == static_cast<int>( campaignPower_t::Count ) );
	if ( ForceStartBlockedSP( actor, actions[ static_cast<int>( power ) ] ) ||
		 !ForceAvailableSP( CampaignForcePower( actor ), def.cost ) ||
		 ( power == campaignPower_t::Rage &&
		   !RageReadyJK3( player, actor.health, args.GetInt( "force_rage_recovery" ), now ) ) ) {
		return false;
	}
	if ( power == campaignPower_t::Rage ) {
		ForcePowerStopJK3( actor, campaignPower_t::Protect );
		ForcePowerStopJK3( actor, campaignPower_t::Absorb );
	} else if ( power == campaignPower_t::Protect || power == campaignPower_t::Absorb ) {
		ForcePowerStopJK3( actor, campaignPower_t::Rage );
	}
	DebounceForceDeactivateTime( actor, now );
	StartTimedPowerJK3( actor, power, rank );
	if ( ForceGestureJK3( power, rank, jkxSaberMoveController::IsPaired( &actor ) ) ) {
		if ( power == campaignPower_t::Absorb || power == campaignPower_t::Rage ) {
			InterruptForceSaberSP( actor );
		}
		if ( rank == 1 && power != campaignPower_t::Rage && actor.GetPhysics( )->HasGroundContacts( ) ) {
			actor.GetPhysics( )->SetLinearVelocity( vec3_origin );
		}
		const char *clip = power == campaignPower_t::Rage	  ? "BOTH_FORCE_RAGE"
						   : power == campaignPower_t::Absorb ? "BOTH_FORCE_ABSORB"
						   : rank == 1						  ? "BOTH_FORCE_PROTECT"
															  : "BOTH_FORCE_PROTECT_FAST";
		idAnimator &rig	 = *actor.GetAnimator( );
		const int	anim = rig.GetAnim( clip );
		if ( anim ) {
			const int hold = rig.AnimLength( anim );
			if ( player ) {
				StartJK2ForceGesture( static_cast<idPlayer &>( actor ), clip, hold );
			} else {
				rig.PlayAnim( ANIMCHANNEL_TORSO, anim, now, 0 );
				args.SetInt( "force_weapon_until", now + hold );
				if ( jkx::ForceGestureLegsJK3( power, rank ) ) {
					rig.PlayAnim( ANIMCHANNEL_LEGS, anim, now, 0 );
				}
				if ( rank == 1 ) {
					actor.SetPainDebounceTime( now + hold );
				}
			}
			if ( rank == 1 ) {
				args.SetInt( "force_stand_until", now + hold );
			}
		}
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "FORCE_START actor=%s power=%s rank=%d t=%d until=%d energy=%d\n", actor.GetName( ), def.name,
						  rank, now, args.GetInt( def.until ), CampaignForcePower( actor ) );
	}
	return true;
}

void ForcePowersUpdateJK3( idActor &actor, bool allowed ) {
	idDict &args = actor.spawnArgs;
	for ( int i = 0; i < int( campaignPower_t::Count ); ++i ) {
		const campaignPower_t power = campaignPower_t( i );
		if ( !args.GetInt( campaignPowers[ i ].until ) ) {
			continue;
		}
		const int rank = ActiveRank( actor, power );
		if ( !allowed || !rank || actor.health <= 0 ) {
			ForcePowerStopJK3( actor, power );
		} else if ( power == campaignPower_t::Rage && args.GetInt( "force_rage_tick" ) < gameLocal.time ) {
			actor.health = Max( 1, actor.health - 2 );
			args.SetInt( "force_rage_tick", gameLocal.time + RageInterval( rank ) );
		}
	}
}

int AbsorbConversion( idEntity &target, int level, int spent ) {
	const int absorb = ActiveRank( target, campaignPower_t::Absorb );
	if ( !absorb ) {
		return level;
	}
	const int maximum = ForceMaximumJK3( target.spawnArgs.GetInt( "forcePowerMax" ) );
	const int energy  = target.spawnArgs.GetInt( "forcePower", "100" );
	target.spawnArgs.SetInt( "forcePower", AbsorbBalanceJK3( energy, maximum, spent, absorb ) );
	ForceSoundJK3( target, "absorbhit" );
	return Max( 0, level - absorb );
}

int ForceDamage( idActor &actor, const idEntity *attacker, const idDict &def, int damage ) {
	if ( damage <= 0 || !AcademyForce( actor ) || def.GetBool( "noProtection" ) || def.GetBool( "noGod" ) ||
		 def.GetBool( "die_on_impact" ) ) {
		return damage;
	}
	const int rage = ActiveRank( actor, campaignPower_t::Rage );
	if ( rage ) {
		// LocationDamage checks survival after shields and hit-location scaling.
		return damage / ( 2 * rage );
	}
	if ( def.GetBool( "force_hostile" ) ) {
		// The power already applied WP_AbsorbConversion. Raven disabled
		// the former damage-to-Force conversion in G_Damage.
		return damage;
	}
	const int protect = ActiveRank( actor, campaignPower_t::Protect );
	if ( !protect ) {
		return damage;
	}
	const char *name  = def.GetString( "classname" );
	const bool	crush = !idStr::Icmp( name, "damage_crush" ) || !idStr::Icmp( name, "damage_moverCrush" ) ||
						!idStr::Icmp( name, "damage_tower_crush" );
	if ( def.GetBool( "ignore_protect" ) || !idStr::Icmp( name, "damage_telefrag" ) ||
		 !idStr::Icmp( name, "damage_suicide" ) || ( crush && attacker && attacker->IsType( idActor::Type ) ) ||
		 ( !idStr::Icmp( name, "damage_fall" ) && actor.IsType( idAI::Type ) &&
		   actor.spawnArgs.GetBool( "die_on_impact" ) ) ) {
		return damage;
	}
	if ( gameLocal.random.RandomInt( 5 ) == 0 ) {
		ForceSoundJK3( actor, "protecthit" );
	}
	return ProtectDamage( damage, protect );
}
} // namespace jkx
