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
	}
	args.Delete( def.until );
	if ( power == campaignPower_t::Drain && actor.IsType( idPlayer::Type ) && actor.health <= 0 ) {
		args.Delete( "force_stand_until" );
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "FORCE_STOP actor=%s power=%s t=%d energy=%d\n", actor.GetName( ), def.name, gameLocal.time,
						  GetForcePower( args ) );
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
	jkxCampaign::RecordPower( actor, def.name );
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
	if ( ForceStartBlockedSP( actor,
							  power == campaignPower_t::Rage ? forceActionSP_t::Rage : forceActionSP_t::Other ) ||
		 !ForceAvailableSP( GetForcePower( args ), def.cost ) ||
		 ( power == campaignPower_t::Rage &&
		   ( args.GetInt( "force_rage_recovery" ) >= now || actor.health < ( player ? 25 : 10 ) ) ) ) {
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
				if ( rank == 1 ) {
					rig.PlayAnim( ANIMCHANNEL_LEGS, anim, now, 0 );
				}
			}
			if ( rank == 1 ) {
				args.SetInt( "force_stand_until", now + hold );
			}
		}
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "FORCE_START actor=%s power=%s rank=%d t=%d until=%d energy=%d\n", actor.GetName( ), def.name,
						  rank, now, args.GetInt( def.until ), GetForcePower( args ) );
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
	if ( spent > 0 ) {
		const int maximum = ForceMaximumJK3( target.spawnArgs.GetInt( "forcePowerMax" ) );
		target.spawnArgs.SetInt( "forcePower",
								 Min( maximum, GetForcePower( target.spawnArgs ) + AbsorbGain( spent, absorb ) ) );
	}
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
		const int absorb = ActiveRank( actor, campaignPower_t::Absorb );
		if ( absorb && def.GetBool( "electrocute" ) ) {
			const int gain = Min( damage, absorb * 5 );
			const int maximum = ForceMaximumJK3( actor.spawnArgs.GetInt( "forcePowerMax" ) );
			actor.spawnArgs.SetInt( "forcePower", Min( maximum, GetForcePower( actor.spawnArgs ) + gain ) );
			return damage - gain;
		}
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
