// Copyright (C) 2026 JKX
#include "JediPower.h"
#include "../../combat/HitLocation.h"
#include "../ForceRegen.h"
#include "../../mp/Throw.h"
#include "../../mp/Drain.h"
#include "../../mp/ForceDefense.h"
#include "../../mp/DamageContact.h"
#include "../../mp/HeldForce.h"
#include "../../force/Lightning.h"

namespace jkx {
static int JediPowerIndexJK3MP( const char *name ) {
	static const char *const names[] = { "heal",		  "jump",		   "speed",		"push",	 "pull",
										 "mindtrick",	  "grip",		   "lightning", "rage",	 "protect",
										 "absorb",		  "teamheal",	   "teamforce", "drain", "sight",
										 "saber_offense", "saber_defense", "saberthrow" };
	static_assert( sizeof( names ) / sizeof( names[ 0 ] ) == forceLoadout_t::Count );
	for ( int i = 0; i < forceLoadout_t::Count; ++i ) {
		if ( !idStr::Cmp( name, names[ i ] ) ) {
			return i;
		}
	}
	return -1;
}

static int JediPowerRankJK3MP( const idDict &args, const char *name ) {
	return idMath::ClampInt( 0, 3, args.GetInt( va( "force_%s_level", name ) ) );
}

static void JediEnhancementJK3MP( idDict &args, const enhancementMP_t &state ) {
	args.SetBool( "force_rage", state.rageUntil != 0 );
	args.SetBool( "force_absorb", state.absorbUntil != 0 );
	args.SetBool( "force_protect", state.protectUntil != 0 );
	args.SetInt( "forceRageRecoveryTime", state.rageRecovery );
}

static bool JediPowerTraceJK3MP( jkxNPC &self, idEntity &victim, const idVec3 &start, const idVec3 &end ) {
	trace_t trace;
	gameLocal.TracePoint( &self, trace, start, end, MASK_SHOT_BOUNDINGBOX, &self );
	return trace.fraction == 1 || trace.c.entityNum == victim.entityNumber;
}
}

bool jkxNPC::JediPowerAvailableJK3MP( const char *power, int overrideCost ) const {
	return gameLocal.isServer && health > 0 &&
		   !jkx::ItemActiveJK3MP( spawnArgs.GetInt( "ysalamiriUntil" ), gameLocal.time ) &&
		   jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3MP &&
		   jkx::JediPowerReserveJK3MP( jkx::JediPowerIndexJK3MP( power ), jkx::JediPowerRankJK3MP( spawnArgs, power ),
									   spawnArgs.GetInt( "forcePower", "100" ), overrideCost,
									   gameLocal.serverInfo.GetInt( "g_forcePowerDisable" ),
									   spawnArgs.GetBool( va( "force_%s", power ) ) );
}

bool jkxNPC::JediDodgeEvasionJK3MP( const idVec3 &point ) {
	if ( !gameLocal.isServer || health <= 0 || aifl.dead || GetGameTitle( ) != jkx::GAME_JK3 ) {
		return false;
	}
	const int mode = cvarSystem->GetCVarInteger( "g_forceDodge" );
	// No NPC behavior selects FP_SEE automatically. A learned rank alone
	// must never make an unsuspecting Jedi dodge a rifle shot.
	const bool seeing = spawnArgs.GetBool( "force_sight" );
	if ( !mode || ( mode != 2 && !seeing ) ) {
		return false;
	}
	const int  now	  = gameLocal.time;
	int		   energy = spawnArgs.GetInt( "forcePower", "100" );
	const int  speed  = spawnArgs.GetInt( "force_speed_level" );
	const bool busy =
		spawnArgs.GetInt( "forceHandExtend" ) || spawnArgs.GetInt( "weaponUntil" ) > now ||
		spawnArgs.GetInt( "bobaWeaponUntil" ) > now ||
		( arenaSaberMoves.get( ) && arenaSaberMoves->Current( ) != jkx::LS_READY && arenaSaberMoves->EndTime( ) > now );
	const bool active = jediEnhancementJK3MP.Active( ) || spawnArgs.GetBool( "force_speed" ) ||
						spawnArgs.GetBool( "force_grip" ) || spawnArgs.GetBool( "force_lightning" ) ||
						spawnArgs.GetBool( "force_drain" );
	if ( !jkx::JediRifleDodgeJK3MP( mode, physicsObj.OnGround( ), busy, seeing, spawnArgs.GetInt( "force_sight_level" ),
									active, speed, energy ) ) {
		return false;
	}
	// The Speed die is spent before checking the hit location, even for
	// a leg hit. Disruptor traces classify the actual contact point.
	if ( mode == 2 && ( JediLockedJK3MP( ) || IsInVehicle( ) || !JediPowerAvailableJK3MP( "speed" ) ||
						!jkx::JediDodgeRollJK3MP( speed, 1 + JediRandomJK3MP( 7 ) ) ) ) {
		return false;
	}
	const int anim = jkx::DodgeAnimMP( jkx::GetHitLocation( *this, INVALID_JOINT, &point ) );
	if ( !anim ) {
		return false;
	}
	static const char *const poses[] = { NULL, "BOTH_DODGE_FL", "BOTH_DODGE_FR", "BOTH_DODGE_L", "BOTH_DODGE_R" };
	jkx::PlayClipJK3MP( animator, poses[ anim ] );
	spawnArgs.SetInt( "forceHandExtend", jkx::handExtendDodgeJK3MP );
	spawnArgs.SetInt( "forceHandExtendTime", now + 300 );
	spawnArgs.SetInt( "dodgeUntil", now + 300 );
	if ( mode == 2 ) {
		// ForceSpeed(500) can fail the override-cost test after the dodge
		// already succeeded. Do not spend the ordinary Speed cost instead.
		int until = 0;
		if ( jkx::DodgeSpeedMP( true, now, energy, until ) ) {
			spawnArgs.SetBool( "force_speed", true );
			spawnArgs.SetInt( "force_speed_until", until );
			spawnArgs.SetInt( "forcePower", energy );
		}
	}
	StartSoundShader( declManager->FindSound( "jkx/jk2/force/speed" ), SND_CHANNEL_BODY, 0, true, NULL );
	return true;
}

void jkxNPC::JediPowerStopJK3MP( const char *power ) {
	const int  index = jkx::JediPowerIndexJK3MP( power );
	const bool grip	 = index == jkx::forceLoadout_t::Grip;
	if ( !grip && index != jkx::forceLoadout_t::Lightning && index != jkx::forceLoadout_t::Drain ) {
		return;
	}
	if ( !spawnArgs.GetBool( va( "force_%s", power ) ) ) {
		return;
	}
	spawnArgs.SetBool( va( "force_%s", power ), false );
	const int cooldown = grip ? 3000 : jkx::DrainCooldownMP( jkx::JediPowerRankJK3MP( spawnArgs, power ) );
	spawnArgs.SetInt( va( "force_%s_ready", power ), gameLocal.time + cooldown );
	spawnArgs.SetInt( "gripTarget", 0 );
	if ( spawnArgs.GetInt( "forceHandExtend" ) == 3 ) {
		spawnArgs.Delete( "forceHandExtend" );
		spawnArgs.Delete( "forceHandExtendTime" );
	}
}

bool jkxNPC::JediPowerStartJK3MP( const char *power ) {
	using fp = jkx::forceLoadout_t;
	if ( !JediPowerAvailableJK3MP( power ) || spawnArgs.GetBool( va( "force_%s", power ) ) ) {
		return false;
	}
	const int now	  = gameLocal.time;
	const int index	  = jkx::JediPowerIndexJK3MP( power );
	const int rank	  = jkx::JediPowerRankJK3MP( spawnArgs, power );
	int		  energy  = spawnArgs.GetInt( "forcePower", "100" );
	const int maximum = spawnArgs.GetInt( "max_health", "100" );
	if ( index == fp::Heal ) {
		const int gain = jkx::ForceHeal( true, rank, health, maximum, energy );
		if ( !gain ) {
			return false;
		}
		health += gain;
	} else if ( index == fp::Push && JediLockedJK3MP( ) ) {
		// ForceThrow banks hits against the paired blade. It must not move
		// the opponent or interrupt the paired pose with a casting anim.
		if ( spawnArgs.GetInt( "forceHandExtend" ) || spawnArgs.GetInt( "force_push_ready" ) > now ||
			 !ArenaSaberMoves( ).PushSaberLock( rank ) ) {
			return false;
		}
		energy -= jkx::JediPowerCostJK3MP( index, rank );
		spawnArgs.SetInt( "force_push_ready", now + 1500 );
		StartSoundShader( declManager->FindSound( "jkx/jk2/force/push" ), SND_CHANNEL_BODY, 0, true, NULL );
	} else if ( index == fp::Speed ) {
		int	  until	 = 0;
		int	  cancel = 0;
		float scale	 = 1;
		if ( !jkx::ForceSpeed( rank, now, energy, until, cancel, scale, jkx::gameVariant_t::JK3MP ) ) {
			return false;
		}
		spawnArgs.SetBool( "force_speed", true );
		spawnArgs.SetInt( "force_speed_until", until );
	} else if ( index == fp::Rage || index == fp::Absorb || index == fp::Protect ) {
		if ( !jediEnhancementJK3MP.Toggle( index, rank, now, health, energy, 0, true ) ) {
			return false;
		}
		jkx::JediEnhancementJK3MP( spawnArgs, jediEnhancementJK3MP );
		SendBodyPowerJK3MP( -1 );
	} else {
		idEntity *target = GetEnemy( );
		if ( !target || !ValidEnemyJK3MP( *target, true ) || !target->IsType( idActor::Type ) ||
			 jkx::ItemActiveJK3MP( target->spawnArgs.GetInt( "ysalamiriUntil" ), now ) ||
			 spawnArgs.GetInt( "forceHandExtend" ) || spawnArgs.GetInt( va( "force_%s_ready", power ) ) > now ) {
			return false;
		}
		const idVec3 eye	  = jk2::ActorHeadSpot( *this );
		const idVec3 end	  = target->GetPhysics( )->GetAbsBounds( ).GetCenter( );
		idVec3		 dir	  = end - eye;
		const float	 distance = dir.Normalize( );
		const float	 dot	  = dir * idAngles( dir.ToAngles( ).pitch, move.current_yaw, 0 ).ToForward( );
		const bool	 clear	  = jkx::JediPowerTraceJK3MP( *this, *target, eye, end );
		const char	*pose	  = "BOTH_FORCEGRIP_HOLD";
		int			 hand	  = 3;
		int			 until	  = now + 20000;
		if ( index == fp::Push || index == fp::Pull ) {
			const bool pull = index == fp::Pull;
			if ( !jkx::ThrowReachMP(
					 distance, dot,
					 jkx::JediPowerTraceJK3MP( *this, *target, GetPhysics( )->GetAbsBounds( ).GetCenter( ), end ), true,
					 clear ) ) {
				return false;
			}
			hand  = pull ? 2 : 1;
			until = now + jkx::ThrowDuration( pull );
			pose  = pull ? "BOTH_FORCEPULL" : "BOTH_FORCEPUSH";
			energy -= 20;
			if ( target->IsType( jkxMultiplayerPlayer::Type ) ) {
				static_cast<jkxMultiplayerPlayer *>( target )->ReceiveThrowJK3MP( *this, rank, pull );
			} else {
				const int defense  = jkx::JediPowerRankJK3MP( target->spawnArgs, power );
				const int speed	   = jkx::ThrowSpeed( rank, defense, distance );
				idVec3	  velocity = dir * ( pull ? -speed : speed );
				if ( !int( target->GetPhysics( )->GetLinearVelocity( ).z ) ) {
					velocity.z = Max( 128.0f, velocity.z );
				}
				target->GetPhysics( )->SetLinearVelocity( velocity );
			}
		} else {
			if ( index == fp::Grip ) {
				if ( !clear || distance > 256 || dot <= 0.9f || target->spawnArgs.GetBool( "force_absorb" ) ||
					 ( target->IsType( jkxMultiplayerPlayer::Type ) &&
					   static_cast<jkxMultiplayerPlayer *>( target )->HasYsalamiri( ) ) ) {
					return false;
				}
				energy -= 30;
				spawnArgs.SetInt( "gripTarget", gameLocal.GetSpawnId( target ) );
				spawnArgs.SetInt( "gripStarted", now );
				spawnArgs.SetInt( "gripDamageTime", 0 );
				spawnArgs.SetInt( "gripMoveTime", 0 );
				spawnArgs.SetInt( "gripDrainTime", 0 );
				spawnArgs.SetBool( "gripSqueezed", false );
				until = now + jkx::GripDuration( rank );
			} else if ( index == fp::Lightning && energy >= 25 ) {
				pose = "BOTH_FORCELIGHTNING_HOLD";
				--energy;
				until = now + 500;
			} else if ( index == fp::Drain && energy >= 25 ) {
				until = now + 500;
			} else {
				return false;
			}
			spawnArgs.SetBool( va( "force_%s", power ), true );
			spawnArgs.SetInt( "jediPowerEnd", until );
		}
		spawnArgs.SetInt( "forceHandExtend", hand );
		spawnArgs.SetInt( "forceHandExtendTime", hand == 3 ? now + 20000 : until );
		const int anim = animator.GetAnim( pose );
		if ( anim ) {
			animator.PlayAnim( ANIMCHANNEL_TORSO, anim, now, 0 );
		}
	}
	spawnArgs.SetInt( "forcePower", energy );
	spawnArgs.SetInt( "forceRegenTime", now );
	return true;
}

void jkxNPC::ReceiveLightningFromJK3MP( idActor &caster, int rank, bool melee, const idVec3 &direction,
										const idVec3 &impactPoint ) {
	if ( gameLocal.isClient || health <= 0 || !fl.takedamage || GetGameTitle( ) != jkx::GAME_JK3 ||
		 jkx::ItemActiveJK3MP( spawnArgs.GetInt( "ysalamiriUntil" ), gameLocal.time ) ||
		 !jkx::JediLightningTargetJK3MP( jkx::SiegeJK3MP( ), jkx::ForceClass( *this, "vehicle" ) ) ) {
		return;
	}
	const int now	  = gameLocal.time;
	int		  reserve = spawnArgs.GetInt( "forcePower", "100" );
	if ( spawnArgs.GetInt( "lightningImmuneUntil" ) >= now ) {
		spawnArgs.SetInt( "forcePower", Min( 100, reserve + 1 ) );
		return;
	}
	const int roll	   = 1 + JediRandomJK3MP( 2 );
	const int absorb   = spawnArgs.GetBool( "force_absorb" ) ? jkx::JediPowerRankJK3MP( spawnArgs, "absorb" ) : 0;
	const int residual = jkx::AbsorbConversionMP( rank, absorb, 1, reserve );
	if ( residual >= 0 ) {
		spawnArgs.SetInt( "forcePower", reserve );
		spawnArgs.SetInt( "lightningImmuneUntil", now + jkx::LightningImmunityMP( residual ) );
	}
	const int damage = jkx::LightningDamageMP( true, melee, rank, residual < 0 ? roll : int( residual > 0 ) );
	if ( damage ) {
		jkx::DamageAtContactMP( *this, &caster, &caster, direction, "damage_lightning_mp", damage, INVALID_JOINT,
								impactPoint );
	}
	// Even a fully absorbed first hit can electrify and expose the target.
	if ( !JediRandomJK3MP( 3 ) ) {
		const char *cue = va( "jkx/jk2/force/lightninghit%d", 1 + JediRandomJK3MP( 3 ) );
		StartSoundShader( declManager->FindSound( cue, false ), SND_CHANNEL_BODY, 0, true, NULL );
	}
	const int until	   = spawnArgs.GetInt( "shockedUntil" );
	const int deadline = jkx::ElectrifyTime( now, until );
	if ( deadline != until ) {
		spawnArgs.SetInt( "shockedUntil", deadline );
		SendBodyPowerJK3MP( -1 );
	}
	if ( spawnArgs.GetBool( "cloaked" ) ) {
		// Jedi_CheckCloak does not consult the player's item toggle lockout.
		JediCloakJK3MP( false );
	}
}

bool jkxNPC::JediArcJK3MP( const idVec3 &eye, const idVec3 &forward, bool drain, int rank ) {
	jkxNPC	   &self = *this;
	idEntity   *targets[ MAX_GENTITIES ];
	const float radius = drain ? jkx::drainRadiusMP : jkx::lightningRadiusMP;
	idVec3		impact = vec3_origin;
	int			count  = 0;
	if ( rank < 3 ) {
		trace_t trace;
		gameLocal.TracePoint( &self, trace, eye, eye + forward * 2048, MASK_SHOT_BOUNDINGBOX, &self );
		if ( trace.fraction <= 0 || trace.fraction >= 1 ) {
			return false;
		}
		impact			   = trace.endpos;
		targets[ count++ ] = gameLocal.GetTraceEntity( trace );
	} else {
		count = gameLocal.EntitiesTouchingBounds( &self, idBounds( eye ).Expand( radius ), MASK_ALL, targets,
												  MAX_GENTITIES );
	}
	const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( eye );
	bool			  hit = false;
	for ( int i = 0; i < count; ++i ) {
		idEntity *victim = targets[ i ];
		if ( !victim || !victim->IsType( idActor::Type ) || !victim->fl.takedamage ||
			 jkx::ItemActiveJK3MP( victim->spawnArgs.GetInt( "ysalamiriUntil" ), gameLocal.time ) ||
			 !self.ValidEnemyJK3MP( *victim, true ) ) {
			continue;
		}
		const idBounds &bounds = victim->GetPhysics( )->GetAbsBounds( );
		idVec3			dir	   = bounds.GetCenter( ) - eye;
		dir.Normalize( );
		if ( rank >= 3 && ( !jkx::LightningTarget( bounds.ShortestDistance( eye ), dir * forward, radius ) ||
							!gameLocal.pvs.InCurrentPVS( pvs, bounds.GetCenter( ) ) ||
							!jkx::JediPowerTraceJK3MP( self, *victim, eye, bounds.GetCenter( ) ) ) ) {
			continue;
		}
		hit		   = true;
		int amount = 0;
		if ( victim->IsType( jkxMultiplayerPlayer::Type ) ) {
			jkxMultiplayerPlayer &player = static_cast<jkxMultiplayerPlayer &>( *victim );
			if ( drain ) {
				amount = player.ReceiveDrainJK3MP( rank );
			} else {
				player.ReceiveLightningJK3MP( self, rank );
			}
		} else if ( !drain && victim->IsType( jkxNPC::Type ) ) {
			static_cast<jkxNPC *>( victim )->ReceiveLightningFromJK3MP(
				self, rank, jkxWeaponFire::Equipped( self ) == jkx::weapon_t::WP_MELEE, rank < 3 ? forward : dir,
				rank < 3 ? impact : bounds.GetCenter( ) );
		} else {
			int		  reserve  = victim->spawnArgs.GetInt( "forcePower", "100" );
			const int absorb   = victim->spawnArgs.GetBool( "force_absorb" )
									 ? jkx::JediPowerRankJK3MP( victim->spawnArgs, "absorb" )
									 : 0;
			const int residual = jkx::AbsorbConversionMP( rank, absorb, 1, reserve );
			if ( drain && reserve ) {
				amount	= jkx::DrainAmountMP( rank, residual );
				reserve = Max( 0, reserve - amount );
				victim->spawnArgs.SetInt( "forceRegenTime", gameLocal.time + 800 );
			}
			victim->spawnArgs.SetInt( "forcePower", reserve );
			if ( !drain && residual != 0 ) {
				victim->Damage( &self, &self, dir, "damage_lightning_mp", residual < 0 ? 1 + JediRandomJK3MP( 2 ) : 1,
								INVALID_JOINT );
			}
		}
		if ( amount ) {
			self.health = jkx::DrainHealMP( self.health, self.spawnArgs.GetInt( "max_health", "100" ), amount );
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return hit;
}

void jkxNPC::JediPowerUpdateJK3MP( ) {
	const int now	 = gameLocal.time;
	const bool suppressed = jkx::ItemActiveJK3MP( spawnArgs.GetInt( "ysalamiriUntil" ), now );
	int		  energy = spawnArgs.GetInt( "forcePower", "100" );
	const bool boon		  = jkx::ItemActiveJK3MP( spawnArgs.GetInt( "boonUntil" ), now );
	const int  before	  = boon ? energy : 0;
	const int active = jediEnhancementJK3MP.Active( );
	if ( active ) {
		const char *name = jediEnhancementJK3MP.rageUntil	  ? "rage"
						   : jediEnhancementJK3MP.absorbUntil ? "absorb"
															  : "protect";
		jediEnhancementJK3MP.Update( true, jkx::JediPowerRankJK3MP( spawnArgs, name ), now, !suppressed, energy,
									 health );
		jkx::JediEnhancementJK3MP( spawnArgs, jediEnhancementJK3MP );
		if ( active != jediEnhancementJK3MP.Active( ) ) {
			SendBodyPowerJK3MP( -1 );
		}
	}
	if ( spawnArgs.GetBool( "force_speed" ) &&
		 ( suppressed || !jkx::SpeedActive( now, spawnArgs.GetInt( "force_speed_until" ) ) ) ) {
		spawnArgs.SetBool( "force_speed", false );
	}
	const int hand = spawnArgs.GetInt( "forceHandExtend" );
	if ( ( hand == 1 || hand == 2 ) && now > spawnArgs.GetInt( "forceHandExtendTime" ) ) {
		spawnArgs.Delete( "forceHandExtend" );
		spawnArgs.Delete( "forceHandExtendTime" );
	}
	const bool grip		 = spawnArgs.GetBool( "force_grip" );
	const bool drain	 = spawnArgs.GetBool( "force_drain" );
	const bool lightning = spawnArgs.GetBool( "force_lightning" );
	const bool held		 = grip || drain || lightning;
	if ( held ) {
		const char *power  = grip ? "grip" : drain ? "drain" : "lightning";
		const int	rank   = jkx::JediPowerRankJK3MP( spawnArgs, power );
		const char *button = grip ? "gripping" : drain ? "draining" : "holdLightning";
		const int	end	   = spawnArgs.GetInt( "jediPowerEnd" );
		idEntity   *target = GetEnemy( );
		const bool	down   = spawnArgs.GetInt( button ) > now || ( lightning && rank == 1 && end >= now );
		if ( suppressed || !down || !rank || hand != 3 || IsHidden( ) || aifl.scripted || CinematicOrder( ) ||
			 health <= 0 || !target || !ValidEnemyJK3MP( *target, true ) || now > end ||
			 ( grip && jkx::ItemActiveJK3MP( target->spawnArgs.GetInt( "ysalamiriUntil" ), now ) ) ||
			 now > spawnArgs.GetInt( "forceHandExtendTime" ) || ( !grip && energy < 25 ) ) {
			JediPowerStopJK3MP( power );
		} else {
			const idVec3 eye	  = jk2::ActorHeadSpot( *this );
			const idVec3 center	  = target->GetPhysics( )->GetAbsBounds( ).GetCenter( );
			idVec3		 dir	  = center - eye;
			const float	 distance = dir.Normalize( );
			const idVec3 forward  = idAngles( dir.ToAngles( ).pitch, move.current_yaw, 0 ).ToForward( );
			if ( grip ) {
				int		   next	 = spawnArgs.GetInt( "gripDrainTime" );
				const bool same	 = spawnArgs.GetInt( "gripTarget" ) == gameLocal.GetSpawnId( target );
				const bool clear = jkx::JediPowerTraceJK3MP( *this, *target, eye, center );
				if ( !jkx::JediContinueGripJK3MP( rank, same, now, end, distance, dir * forward, clear ) ||
					 !jkx::DrainGripJK3MP( now, next, energy ) || target->spawnArgs.GetBool( "force_absorb" ) ||
					 ( target->IsType( jkxMultiplayerPlayer::Type ) &&
					   !static_cast<jkxMultiplayerPlayer *>( target )->ReceiveGripJK3MP( *this, rank ) ) ) {
					JediPowerStopJK3MP( power );
				} else {
					spawnArgs.SetInt( "gripDrainTime", next );
					if ( !target->IsType( idPlayer::Type ) ) {
						target->spawnArgs.SetInt( "force_grip_until", now + 1000 );
					}
					if ( now > spawnArgs.GetInt( "gripDamageTime" ) ) {
						spawnArgs.SetInt( "gripDamageTime", now + 1000 );
						target->Damage( this, this, vec3_origin, "damage_force_grip", 2, INVALID_JOINT );
					}
					if ( rank > 1 && target->health > 0 && now > spawnArgs.GetInt( "gripMoveTime" ) ) {
						idVec3 v = target->GetPhysics( )->GetLinearVelocity( );
						if ( rank == 2 ) {
							v.z = 30;
						} else {
							v				   = eye + forward * 128 + idVec3( 0, 0, 16 ) - center;
							const float length = v.Normalize( );
							v *= jkx::GripTransportSpeed( length );
						}
						target->GetPhysics( )->SetLinearVelocity( v );
						spawnArgs.SetInt( "gripMoveTime", now + 300 );
					}
					const int squeeze = jkx::GripSqueeze( rank, now - spawnArgs.GetInt( "gripStarted" ),
														  spawnArgs.GetBool( "gripSqueezed" ) );
					if ( squeeze && target->health > 0 ) {
						spawnArgs.SetBool( "gripSqueezed", true );
						target->Damage( this, this, vec3_origin, "damage_force_grip", squeeze, INVALID_JOINT );
					}
				}
			} else {
				if ( rank > 1 ) {
					spawnArgs.SetInt( "jediPowerEnd", now + 500 );
				}
				const bool hit = JediArcJK3MP( eye, forward, drain, rank );
				energy -= drain ? jkx::DrainCostMP( true, rank, hit ) : 1;
			}
		}
	}
	int		  regen	   = spawnArgs.GetInt( "forceRegenTime" );
	const int interval = Max( 1, gameLocal.serverInfo.GetInt( "g_forceRegenTime", "200" ) );
	jkx::RegenerateForceJK3MP( now, interval, held || active || spawnArgs.GetBool( "force_speed" ), boon, regen,
							   energy );
	spawnArgs.SetInt( "forceRegenTime", regen );
	spawnArgs.SetInt( "forcePower", jkx::ForceBoonReserveMP( before, energy ) );
}
