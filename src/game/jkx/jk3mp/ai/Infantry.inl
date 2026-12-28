// Copyright (C) 2026 JKX
#include "Infantry.h"
#include "../../mp/vehicle/ArenaEmplaced.h"
#include "Sniper.h"
#include "../../ai/Attack.h"
#include "../../ai/FollowerAim.inl"
#include "BobaFett.h"
#include "../../ai/StormtrooperTactics.h"
#include "../../weapon/WeaponMelee.h"
#include "../../weapon/BoltProjectile.h"
#include "../../common/weapon/MissileBounce.h"

namespace jkx {

static void InfantryAttackPoseJK3MP( idAnimator &body, weapon_t weapon, bool alternate ) {
	const char *pose = InfantryAttackClipJK3MP( weapon, alternate );
	const int	clip = body.GetAnim( pose );
	if ( clip ) {
		// BG_StartTorsoAnim toggles the flip bit even for a repeat shot.
		// Leave the active lower-body stride and its start tick alone.
		body.PlayAnim( ANIMCHANNEL_TORSO, clip, gameLocal.time, BodyBlendMP( "", pose, true, true, false ) );
	}
}

static bool ShootJK3MP( jkxNPC &actor, const idDict &definition, weapon_t weapon, bool alternate,
						const weaponFireProfile_t &profile, const idVec3 &muzzle, const idVec3 &direction ) {
	const bool	  hitscan = weapon == weapon_t::WP_DISRUPTOR;
	const char	 *key	  = hitscan ? ( alternate ? "def_althitscan" : "def_hitscan" )
									: ( alternate ? "def_altprojectile" : "def_projectile" );
	const idDict *attack  = gameLocal.FindEntityDefDict( definition.GetString( key ), false );
	if ( !attack ) {
		return false;
	}
	if ( hitscan ) {
		idDict data = *attack;
		jkxWeaponFire::PrepareHitscan( data, weapon, alternate, profile.charge );
		gameLocal.HitScan( data, muzzle, direction, muzzle, &actor, false, profile.power );
		return true;
	}
	idEntity *entity = NULL;
	if ( !gameLocal.SpawnEntityDef( *attack, &entity ) || !entity ) {
		return false;
	}
	if ( !entity->IsType( idProjectile::Type ) ) {
		entity->PostEventMS( &EV_Remove, 0 );
		return false;
	}
	idProjectile *shot = static_cast<idProjectile *>( entity );
	// Blaster and pistol policy belongs to jkxBoltProjectile::Launch.
	// The converted repeater and flechette damage declarations are shared
	// with campaign weapons. Apply the MP direct damage per projectile.
	float power = profile.power;
	if ( !alternate && ( weapon == weapon_t::WP_REPEATER || weapon == weapon_t::WP_FLECHETTE ) ) {
		const idDict *base = gameLocal.FindEntityDefDict( shot->spawnArgs.GetString( "def_damage" ), false );
		if ( base && base->GetInt( "damage" ) > 0 ) {
			power *= ( weapon == weapon_t::WP_REPEATER ? 14.0f : 12.0f ) / base->GetInt( "damage" );
		}
	}
	shot->Create( &actor, muzzle, direction );
	if ( InfantryGrenadeJK3MP( weapon, alternate ) ) {
		// WP_CreateFlechetteBouncyThing varies speed independently per shot.
		jkxWeaponFire::PrepareProjectile( *shot, weapon, 0.0f, true );
	} else if ( weapon == weapon_t::WP_FLECHETTE ) {
		// Keep arena velocity and damage. PrepareProjectile selects the
		// campaign's slower NPC pellet when the shooter isn't a player.
		shot->spawnArgs.SetInt( "bounce_count", ShrapnelBounces( true, gameLocal.random.RandomInt( 4 ) ) );
	}
	shot->Launch( muzzle, direction, vec3_origin, 0, power );
	jkxWeaponFire::FinishProjectile( *shot, weapon );
	return true;
}

} // namespace jkx

bool jkxNPC::InfantryPatrolJK3MP( ) {
	const int now = gameLocal.time;
	// Sleep shuffle calls the stealth test directly rather than going
	// through patrol's confusion and LOOK_FOR_ENEMIES checks.
	const bool shuffle = !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_sleep" );
	if ( !shuffle && ( combat.fl.ignoreEnemies || spawnArgs.GetInt( "mind_trick_until" ) >= now ||
					   !spawnArgs.GetBool( "look_for_enemies", "1" ) ) ) {
		return false;
	}
	const idVec3		   origin = jkx::OutcastActorOrigin( *this );
	const idVec3		   eyes	  = jk2::ActorHeadSpot( *this );
	const jkx::npcTeamMP_t sought = jkx::ArenaNPCSide( *this, true );
	const float			   range  = spawnArgs.GetFloat( "vis_range", "1024" );
	// NPC_CheckPlayerTeamStealth checks clients in entity order. The
	// immediate proximity test precedes both field of view and LOS.
	for ( int i = 0; i < gameLocal.num_entities; ++i ) {
		idEntity *candidate = gameLocal.entities[ i ];
		if ( !candidate || !( candidate->IsType( idPlayer::Type ) || candidate->IsType( jkxNPC::Type ) ) ||
			 jkx::ArenaNPCSide( *candidate ) != sought || !ValidEnemyJK3MP( *candidate, false ) ) {
			continue;
		}
		idActor		 &actor		 = static_cast<idActor &>( *candidate );
		const idVec3  spot		 = jkx::ArenaSenseOrigin( actor );
		const float	  distanceSq = ( spot - origin ).LengthSqr( );
		const idDict &args		 = actor.spawnArgs;
		const bool	  flying	 = actor.IsType( jkxMultiplayerPlayer::Type )
									   ? static_cast<jkxMultiplayerPlayer &>( actor ).SaberFlight( ).rank != 0
									   : args.GetBool( "saber_inflight" ) || args.GetBool( "saberInFlight" );
		const bool	  blade		 = jkx::InfantryBladeJK3MP( jkx::HasActiveSaber( actor ), flying,
															args.GetInt( "saberHolstered" ), args.GetInt( "mp_sabers" ),
															args.GetInt( "sab_mask1" ), args.GetInt( "sab_mask2" ) );
		const bool	  close		 = jkx::InfantryCloseJK3MP( actor.IsCrouching( ), blade, distanceSq );
		if ( !close && ( !jkx::InfantryVisibleJK3MP( distanceSq, range ) ||
						 !jk2::ActorInFOV( *this, actor, viewAxis[ 0 ], spawnArgs.GetFloat( "hfov", "90" ),
										   spawnArgs.GetFloat( "vfov", "60" ) ) ||
						 !( jkx::ClearSightJK3MP( *this, actor, eyes, spot, 3 ) ||
							jkx::ClearSightJK3MP( *this, actor, eyes, jk2::ActorHeadSpot( actor ), 3 ) ) ) ) {
			continue;
		}
		if ( SetEnemy( candidate ) ) {
			const bool walker = !idStr::Icmp( args.GetString( "npc_class" ), "atst" );
			if ( jkx::InfantryRecordSightJK3MP( close, walker, distanceSq, range ) ) {
				spawnArgs.SetInt( "enemyLastSeenTime", now );
			}
			spawnArgs.SetInt( "attackDelay", now + 500 + jk2::RandomInteger( gameLocal.random, 2001 ) );
			return true;
		}
	}
	return false;
}

namespace jkx {

static void InfantryAimJK3MP( idDict &args, int change, int now, int skill ) {
	if ( !TimerDone( args, "aimDebounce", now ) ) {
		return;
	}
	if ( args.FindKey( "aimDebounce" ) ) {
		args.SetInt( "currentAim", AdjustAimJK3MP( args.GetInt( "currentAim" ), change, args.GetInt( "aim", "3" ) ) );
	}
	args.SetInt( "aimDebounce", now + 500 + ( 3 - skill ) * 100 + jk2::RandomInteger( gameLocal.random, 1001 ) );
}

// NPC_ShotEntity probes the chest with a small box only for the E-11.
// Use centered hull maxima rather than measuring from the feet.
static void ShotEntityJK3MP( jkxNPC &self, trace_t &trace, const idVec3 &muzzle, idEntity &target, weapon_t weapon ) {
	idVec3 spot = ArenaSenseOrigin( target );
	if ( target.IsType( idActor::Type ) ) {
		spot				   = jk2::ActorHeadSpot( static_cast<idActor &>( target ) );
		const idBounds &bounds = target.GetPhysics( )->GetBounds( );
		const bool		walker = !idStr::Icmp( target.spawnArgs.GetString( "npc_class" ), "atst" );
		spot.z -= InfantryChestJK3MP( bounds[ 1 ].z - bounds[ 0 ].z - 24, walker );
	}
	const float half = InfantryLaneJK3MP( weapon );
	if ( half > 0 ) {
		const idVec3 size( half, half, half );
		gameLocal.TraceBounds( &self, trace, muzzle, spot, idBounds( -size, size ), MASK_SHOT_BOUNDINGBOX, &self );
	} else {
		gameLocal.TracePoint( &self, trace, muzzle, spot, MASK_SHOT_BOUNDINGBOX, &self );
	}
}

static bool GlassBrushJK3MP( const idEntity &hit ) {
	return !idStr::Icmp( hit.spawnArgs.GetString( "classname" ), "glass_pane" ) ||
		   hit.spawnArgs.GetBool( "glass_pane" );
}

static void BlockedShotJK3MP( jkxNPC &actor, idEntity *hit ) {
	idDict			   &args  = actor.spawnArgs;
	const int			now	  = gameLocal.time;
	const jk2::squad_t *group = CurrentSquadJK3MP( actor );
	const bool			buddy = group && hit && group->members.FindIndex( gameLocal.GetSpawnId( hit ) ) >= 0;
	const int			until = InfantryDuckUntilJK3MP( args.GetInt( "roamTime" ), args.GetInt( "stick" ) );
	switch ( jk2::ResolveBlockedShot( !TimerDone( args, "duck", now ), !TimerDone( args, "stand", now ), buddy,
									  buddy && !TimerDone( hit->spawnArgs, "duck", now ),
									  buddy && !TimerDone( hit->spawnArgs, "stand", now ) ) ) {
		case jk2::blockedShot_t::DUCK_SQUADMATE:
			hit->spawnArgs.SetInt( "duck", until );
			break;
		case jk2::blockedShot_t::STAND:
			args.SetInt( "stand", until );
			break;
		case jk2::blockedShot_t::SEEK_CLEAR_SHOT:
			args.Delete( "roamTime" );
			args.Delete( "stick" );
			args.Delete( "duck" );
			// Raven writes "attakDelay", leaving the actual attackDelay unchanged.
			break;
	}
}

// NPC_combat's ShootThink consumes the command before NPC_CheckAttackScript
// or ClientThink. Never retry a whole burst because FireWeapon failed to
// spawn a projectile, or spend a burst count per pellet.
static void ConsumeBurstJK3MP( idDict &args, infantryBurstMP_t burst, bool emplaced = false ) {
	const int remaining = args.GetInt( "burstCount" );
	const int roll =
		burst.maximum && !remaining ? jk2::RandomInteger( gameLocal.random, burst.maximum - burst.minimum + 1 ) : 0;
	const arenaShotTiming_t timing = ArenaShotTimingJK3MP( burst, remaining, roll, gameLocal.time );
	args.SetInt( "burstCount", timing.count );
	args.SetInt( "shotTime", emplaced
								 ? EmplacedShotTimeJK3MP( timing, burst, gameLocal.time, g_npcspskill.GetInteger( ) )
								 : timing.shotTime );
	args.SetInt( "attackDebounceTime", timing.attackDebounceTime );
}

static void InfantryShotDelayJK3MP( idDict &args, weapon_t weapon, bool alternate ) {
	const int  skill   = args.FindKey( "burstSkill" ) ? args.GetInt( "burstSkill" ) : g_npcspskill.GetInteger( );
	const bool initial = args.GetBool( "burstAlternate", alternate ? "1" : "0" );
	ConsumeBurstJK3MP( args, InfantryBurstJK3MP( weapon, initial, skill ) );
}

static void RecoverRocketJK3MP( idDict &args, bool fett, bool clear ) {
	const int roll	= clear ? jk2::RandomInteger( gameLocal.random, fett ? 501 : 2001 ) : 0;
	const int delay = RocketRecoveryJK3MP( fett, clear, roll );
	if ( delay ) {
		args.SetInt( fett ? "nextAttackDelay" : "attackDelay", gameLocal.time + delay );
	} else {
		args.Delete( fett ? "bobaWeaponUntil" : "weaponUntil" );
	}
}

} // namespace jkx

bool jkxNPC::EmplacedBehaviorJK3MP( ) {
	idEntityPtr<idEntity> ref;
	ref.SetSpawnId( spawnArgs.GetInt( "emplaced" ) );
	idEntity *entity = ref.GetEntity( );
	if ( !entity || !entity->IsType( jkxArenaEmplaced::Type ) ) {
		spawnArgs.Delete( "emplaced" );
		spawnArgs.Delete( "emplacedIndex" );
		return false;
	}
	jkxArenaEmplaced &gun = *static_cast<jkxArenaEmplaced *>( entity );
	const int		  now = gameLocal.time;
	if ( move.fl.moving ) {
		StopMove( MOVE_STATUS_DONE );
	}
	const bool hurt	  = painTime > now;
	const bool forced = spawnArgs.GetBool( "force_fire" );
	idAngles   view	  = gun.CurrentAim( );
	idEntity  *target = !hurt && CheckEnemyJK3MP( false ) ? GetEnemy( ) : NULL;
	bool	   clear  = false;
	if ( !hurt && !target ) {
		if ( !jk2::RandomInteger( gameLocal.random, 31 ) ) {
			view.yaw += jk2::RandomInteger( gameLocal.random, 181 ) - 90;
		}
		if ( !jk2::RandomInteger( gameLocal.random, 31 ) ) {
			view.pitch = jk2::RandomInteger( gameLocal.random, 41 ) - 20;
		}
	} else if ( target ) {
		const idVec3 eyes = jk2::ActorHeadSpot( *this );
		const idVec3 spot = jkx::ArenaSenseOrigin( *target );
		if ( jkx::ClearSightJK3MP( *this, *target, eyes, spot, 3 ) ||
			 ( target->IsType( idActor::Type ) &&
			   jkx::ClearSightJK3MP( *this, *target, eyes, jk2::ActorHeadSpot( static_cast<idActor &>( *target ) ),
									 3 ) ) ) {
			const idVec3 muzzle = gun.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 46 );
			trace_t		 trace;
			jkx::ShotEntityJK3MP( *this, trace, muzzle, *target, jkx::weapon_t::WP_NONE );
			idEntity *hit = trace.fraction < 1 && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_WORLD
								? gameLocal.entities[ trace.c.entityNum ]
								: NULL;
			// Raven permits a damageable obstruction (glass or another gun).
			clear = hit == target || ( hit && hit->fl.takedamage );
			if ( clear ) {
				jkx::InfantryAimJK3MP( spawnArgs, 2, now, g_npcspskill.GetInteger( ) );
				spawnArgs.SetVector( "enemyLastSeenLocation", spot );
			}
			view = ( spot - muzzle ).ToAngles( );
		}
	}
	view = gun.Aim( view.Normalize180( ) );
	if ( !hurt ) {
		TurnToward( view.yaw );
	}
	idEntity  *opponent = target && target->IsType( idAI::Type ) ? static_cast<idAI *>( target )->GetEnemy( ) : NULL;
	const bool duel		= opponent && jkx::DuelFireJK3MP( true, jkxWeaponFire::Equipped( *target ),
														  jkxWeaponFire::Equipped( *opponent ) );
	const bool attack	= now >= spawnArgs.GetInt( "shotTime" ) &&
						  jkx::EmplacedAttackJK3MP( hurt, forced, clear, spawnArgs.GetBool( "dontFire" ), duel,
													target && jkx::ProtectedTargetJK3MP( *this, *target ) );
	if ( attack ) {
		// Academy emplaced_gun_use swaps ps.weapon directly. It does not
		// call NPC_ChangeWeapon or make the chair the NPC's parent.
		const int skill = spawnArgs.GetInt( "burstSkill" );
		jkx::ConsumeBurstJK3MP(
			spawnArgs,
			jkx::InfantryBurstJK3MP( jkxWeaponFire::Equipped( *this ), spawnArgs.GetBool( "burstAlternate" ), skill ),
			true );
		CheckAttackScript( );
		if ( !ref.GetEntity( ) || health <= 0 ) {
			return true;
		}
	}
	return gun.CommandNPC( *this, view, attack );
}

bool jkxNPC::InfantryBehaviorJK3MP( ) {
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	const bool			allied = jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player;
	if ( ( !allied && jkx::ArenaNPCSide( *this ) != jkx::npcTeamMP_t::Enemy ) || ForcedMarch( ) || aifl.scripted ||
		 WaitingForOrder( ) ) {
		return false;
	}
	const char *state = spawnArgs.GetString( "behavior" );
	if ( *state && idStr::Icmp( state, "bs_default" ) && idStr::Icmp( state, "bs_stand_guard" ) &&
		 idStr::Icmp( state, "bs_patrol" ) && idStr::Icmp( state, "bs_stand_and_shoot" ) &&
		 idStr::Icmp( state, "bs_hunt_and_kill" ) ) {
		return false;
	}
	// NPC_RunBehavior gives enemy weapon specialists first refusal, including
	// actors whose current equipment differs from their initial loadout.
	if ( !allied ) {
		if ( weapon == jkx::weapon_t::WP_THERMAL || weapon == jkx::weapon_t::WP_STUN_BATON ) {
			return GrenadierBehaviorJK3MP( );
		}
		if ( weapon == jkx::weapon_t::WP_DISRUPTOR && spawnArgs.GetBool( "alt_fire" ) ) {
			SniperBehaviorJK3MP( );
			return true;
		}
	}
	if ( !jkx::InfantryWeaponJK3MP( weapon ) ) {
		return false;
	}
	const char *kind = spawnArgs.GetString( "npc_class" );
	if ( idStr::Icmp( kind, "stormtrooper" ) && idStr::Icmp( kind, "swamptrooper" ) && idStr::Icmp( kind, "reborn" ) &&
		 idStr::Icmp( kind, "rodian" ) && idStr::Icmp( kind, "gran" ) && idStr::Icmp( kind, "tusken" ) ) {
		return false;
	}
	const int now	 = gameLocal.time;
	idEntity *target = GetEnemy( );
	const bool forced = spawnArgs.GetBool( "force_fire" );
	if ( forced ) {
		const jkx::infantryRequest_t request = jkx::InfantryRequestJK3MP(
			true, false, now, spawnArgs.GetInt( "shotTime" ), target && jkx::ProtectedTargetJK3MP( *this, *target ) );
		if ( request != jkx::infantryRequest_t::None ) {
			const bool alternate = spawnArgs.GetBool( "alt_fire" );
			jkx::InfantryShotDelayJK3MP( spawnArgs, weapon, alternate );
			if ( request == jkx::infantryRequest_t::Attack ) {
				CheckAttackScript( );
				if ( health <= 0 || target != GetEnemy( ) || weapon != jkxWeaponFire::Equipped( *this ) ) {
					return true;
				}
				if ( now >= spawnArgs.GetInt( "weaponUntil" ) ) {
					// SCF_FIRE_WEAPON uses the current facing even with no enemy.
					const idVec3 eyes	= jk2::ActorHeadSpot( *this );
					const idVec3 muzzle = jkxWeaponFire::CalcMuzzlePointMP( weapon, true, eyes, viewAxis );
					ShootInfantryJK3MP( weapon, alternate, false, eyes, muzzle, muzzle + viewAxis[ 0 ] );
				}
			}
		}
	}
	if ( target && painTime > now ) {
		return true;
	}
	// NPC_BSDefault sends allied infantry into ST_Attack only after contact.
	if ( allied && !target ) {
		if ( spawnArgs.GetBool( "look_for_enemies", "1" ) && CheckClassicEnemyJK3MP( ) ) {
			target = GetEnemy( );
		} else {
			return false;
		}
	}
	if ( allied && target && !ValidEnemyJK3MP( *target, false ) ) {
		if ( !CheckEnemyJK3MP( false ) ) {
			ClearEnemy( target->health <= 0 );
			AlliedPatrolJK3MP( );
			return true;
		}
		target = GetEnemy( );
	}
	if ( target && !ValidEnemyJK3MP( *target, false ) ) {
		ClearEnemy( target->health <= 0 );
		target = NULL;
	}
	if ( !target ) {
		if ( move.moveCommand == MOVE_TO_ENEMY ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "infantryTarget" );
		jkx::CombatSquadJK3MP( *this );
		const bool investigating = spawnArgs.FindKey( "investigateUntil" ) != NULL;
		if ( InfantryPatrolJK3MP( ) ) {
			if ( investigating ) {
				jkx::InvestigationSpeechJK3MP( *this, "snd_detected", 5 );
			}
		} else if ( !InvestigateJK3MP( investigating ) ) {
			UpdateGoalJK3MP( );
		}
		return true;
	}
	if ( spawnArgs.FindKey( "investigateUntil" ) ) {
		if ( spawnArgs.GetBool( "investigateWalk" ) && move.moveCommand == MOVE_TO_POSITION &&
			 move.moveDest.Compare( spawnArgs.GetVector( "investigateDestination" ), 0.01f ) ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "investigateUntil" );
		spawnArgs.Delete( "investigateWalk" );
	}
	if ( !jkx::CombatSquadJK3MP( *this ) && jkx::TimerDone( spawnArgs, "flee", now ) &&
		 DangerJK3MP( jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::DANGER, false ), true ) ) {
		return true;
	}
	const int	 targetId = gameLocal.GetSpawnId( target );
	const idVec3 spot	  = jkx::ArenaSenseOrigin( *target );
	if ( spawnArgs.GetInt( "infantryTarget" ) != targetId ) {
		if ( spawnArgs.GetInt( "infantryTarget" ) && spawnArgs.GetBool( "infantryScout" ) ) {
			ReleaseCombatPoint( );
			jkx::OrderJK3MP( *this, jk2::squadState_t::IDLE );
		}
		spawnArgs.SetInt( "infantryTarget", targetId );
		spawnArgs.SetInt( "lastClearShotTime", now );
		spawnArgs.SetInt( "lastSeenEnemyTime", now );
		spawnArgs.SetVector( "enemyLastSeenPos", spot );
	}
	// ST_Commander acts on the last completed group contact. The current
	// member contributes this frame's sight and shot results afterwards.
	jkx::CommandSquadJK3MP( *this );
	if ( target != GetEnemy( ) || spawnArgs.GetBool( "fleeUnarmed" ) ) {
		return true;
	}
	const int	 skill		= g_npcspskill.GetInteger( );
	const idVec3 eyes		= jk2::ActorHeadSpot( *this );
	idVec3		 delta		= spot - jkx::OutcastActorOrigin( *this );
	const float	 distanceSq = delta.LengthSqr( );
	delta.Normalize( );
	const bool facing	 = jkx::BobaFacingJK3MP( distanceSq, delta * viewAxis[ 0 ] );
	const bool rocket	 = weapon == jkx::weapon_t::WP_ROCKET_LAUNCHER;
	if ( !allied && weapon == jkx::weapon_t::WP_DISRUPTOR && jkx::SniperModeJK3MP( false, distanceSq, false ) > 0 ) {
		spawnArgs.SetBool( "alt_fire", true );
		return true;
	}
	bool alternate = jkx::InfantryAlternateJK3MP( weapon, spawnArgs.GetBool( "alt_fire" ), distanceSq );
	if ( !alternate && spawnArgs.GetBool( "alt_fire" ) ) {
		spawnArgs.SetBool( "alt_fire", false );
	}
	const bool visible =
		jkx::ClearSightJK3MP( *this, *target, eyes, spot, 3 ) ||
		( target->IsType( idActor::Type ) &&
		  jkx::ClearSightJK3MP( *this, *target, eyes, jk2::ActorHeadSpot( static_cast<idActor &>( *target ) ), 3 ) );
	const idVec3 muzzle = jkxWeaponFire::CalcMuzzlePointMP( weapon, true, eyes, viewAxis );
	bool		 clear	= false;
	bool		 ally	= false;
	idVec3		 impact = vec3_origin;
	if ( visible ) {
		spawnArgs.SetInt( "enemyLastSeenTime", now );
		spawnArgs.SetInt( "lastSeenEnemyTime", now );
		spawnArgs.SetVector( "enemyLastSeenPos", spot );
		if ( jkx::InfantryRocketUnsafeJK3MP( weapon, distanceSq ) ) {
			ally = true;
		} else if ( facing ) {
			trace_t trace;
			jkx::ShotEntityJK3MP( *this, trace, muzzle, *target, weapon );
			impact			 = trace.endpos;
			idEntity  *hit	 = trace.fraction < 1 && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_WORLD
								   ? gameLocal.entities[ trace.c.entityNum ]
								   : NULL;
			const bool actor = hit && hit->IsType( idActor::Type );
			clear			 = jkx::InfantryClearJK3MP(
				hit == target, actor && jkx::ArenaNPCSide( *hit ) == jkx::ArenaNPCSide( *this, true ),
				hit && hit->fl.takedamage, hit && jkx::GlassBrushJK3MP( *hit ), hit ? hit->health : 0 );
			ally = actor && jkx::ArenaNPCSide( *hit ) == jkx::ArenaNPCSide( *this );
			jkx::InfantryAimJK3MP( spawnArgs, clear ? 2 : 1, now, skill );
			if ( clear ) {
				spawnArgs.SetInt( "lastClearShotTime", now );
				spawnArgs.SetVector( "enemyLastSeenLocation", spot );
			} else {
				jkx::BlockedShotJK3MP( *this, hit );
			}
		}
	} else if ( SharesPVS( *target ) ) {
		spawnArgs.SetInt( "enemyLastSeenTime", now );
		jkx::InfantryAimJK3MP( spawnArgs, -1, now, skill );
	}
	const bool inPVS = visible || SharesPVS( *target );
	jkx::SquadContactJK3MP( *this, inPVS, visible, clear );
	const bool recovering = rocket && now < spawnArgs.GetInt( "weaponUntil" );
	// Reaching cover ends the retreat even if the flee timer is still running.
	CheckScoutArrivalJK3MP( visible, clear, recovering );
	const bool			scout	 = spawnArgs.GetBool( "infantryScout" );
	const jk2::squad_t *group	 = jkx::CurrentSquadJK3MP( *this );
	const int			lastSeen = group ? group->lastSeenEnemyTime : spawnArgs.GetInt( "lastSeenEnemyTime" );
	const bool			runner	 = group && ( group->stateCounts[ static_cast<int>( jk2::squadState_t::SCOUT ) ] ||
											  group->stateCounts[ static_cast<int>( jk2::squadState_t::TRANSITION ) ] ||
											  group->stateCounts[ static_cast<int>( jk2::squadState_t::RETREAT ) ] );
	if ( recovering ) {
		// During launcher recovery the current goal is retained without a movement command.
		jkx::RecoverRocketJK3MP( spawnArgs, false, clear );
	} else if ( !scout && !spawnArgs.GetInt( "cp_point" ) ) {
		UpdateGoalJK3MP( );
	}
	const jk2::squadState_t order	= static_cast<jk2::squadState_t>( spawnArgs.GetInt( "squadState" ) );
	const bool				retreat = order == jk2::squadState_t::RETREAT;
	const bool running = jkx::InfantryRunnerJK3MP( scout, retreat, order == jk2::squadState_t::TRANSITION );
	const bool moving  = move.fl.moving && !recovering;
	if ( moving ) {
		spawnArgs.Delete( "duck" );
	}
	const bool duck = !jkx::TimerDone( spawnArgs, "duck", now );
	if ( duck != spawnArgs.GetBool( "infantryDuck" ) ) {
		SetCombatPointCrouch( duck );
		spawnArgs.SetBool( "infantryDuck", duck );
	}
	const bool faceEnemy =
		jkx::InfantryFaceEnemyJK3MP( visible, inPVS, scout, retreat, !jkx::TimerDone( spawnArgs, "flee", now ) );
	if ( faceEnemy ) {
		TurnToward( spot );
	} else if ( moving ) {
		// ST_CheckMoveState turns a retreating trooper along the route.
		// Never fire backwards while running away, even with clear LOS.
		TurnToward( move.moveDest );
		return true;
	}
	if ( recovering ) {
		return true;
	}
	idVec3 aim = spot;
	if ( !clear ) {
		// ST_CheckFireState only permits covering fire for another runner.
		const int seen = spawnArgs.GetInt( "enemyLastSeenTime" );
		if ( !runner || running || ally || !facing || !physicsObj.GetLinearVelocity( ).Compare( vec3_origin ) ||
			 seen <= 0 || now - lastSeen >= 10000 || now - seen >= 10000 ||
			 jk2::RandomInteger( gameLocal.random, 11 ) || !spawnArgs.GetVector( "enemyLastSeenLocation", "", aim ) ) {
			return true;
		}
		// ST_CheckFireState reuses the obstructing shot. A new ray from
		// the head is only needed when the lane had no impact position.
		if ( impact == vec3_origin ) {
			trace_t trace;
			gameLocal.TracePoint( this, trace, eyes, eyes + viewAxis[ 0 ] * 8192, MASK_SHOT_BOUNDINGBOX, this );
			impact = trace.endpos;
		}
		const bool explosive =
			rocket || weapon == jkx::weapon_t::WP_FLECHETTE || ( weapon == jkx::weapon_t::WP_REPEATER && alternate );
		if ( !jkx::BobaSuppressJK3MP( explosive, Max( now - lastSeen, now - seen ), ( impact - eyes ).LengthSqr( ),
									  ( impact - aim ).LengthSqr( ) ) ) {
			return true;
		}
		TurnToward( aim );
	}
	idEntity *opponent = target->IsType( idAI::Type ) ? static_cast<idAI *>( target )->GetEnemy( ) : NULL;
	if ( forced || spawnArgs.GetBool( "dontFire" ) || jkx::ProtectedTargetJK3MP( *this, *target ) ||
		 jkx::DuelFireJK3MP( opponent != NULL, jkxWeaponFire::Equipped( *target ),
							 opponent ? jkxWeaponFire::Equipped( *opponent ) : jkx::weapon_t::WP_NONE ) ||
		 now < spawnArgs.GetInt( "weaponUntil" ) || now < spawnArgs.GetInt( "shotTime" ) ||
		 !jkx::TimerDone( spawnArgs, "attackDelay", now ) ) {
		return true;
	}
	jkx::InfantryShotDelayJK3MP( spawnArgs, weapon, alternate );
	const bool guided =
		jkx::InfantryGuideJK3MP( weapon, move.fl.moving, skill ) && !jk2::RandomInteger( gameLocal.random, 4 );
	if ( guided ) {
		// ALT replaces ATTACK for this shot only. NPC_CheckAttackScript tests ATTACK.
		alternate = true;
	} else {
		CheckAttackScript( );
		if ( health <= 0 || target != GetEnemy( ) || target->health <= 0 ||
			 weapon != jkxWeaponFire::Equipped( *this ) ) {
			return true;
		}
	}
	ShootInfantryJK3MP( weapon, alternate, guided, eyes, muzzle, aim );
	return true;
}

void jkxNPC::ShootInfantryJK3MP( jkx::weapon_t weapon, bool alternate, bool guided, const idVec3 &eyes,
								 const idVec3 &muzzle, const idVec3 &aim ) {
	const int now	= gameLocal.time;
	if ( guided ) {
		const int delay = jkx::GuidedAttemptDelayJK3MP( false, jk2::RandomInteger( gameLocal.random, 1501 ) );
		spawnArgs.SetInt( "weaponUntil", now + delay );
		return;
	}
	spawnArgs.SetInt( "attackButtonUntil", now + 100 );
	if ( weapon == jkx::weapon_t::WP_MELEE ) {
		// The shipped arena sends unarmed Reborn to ST_Default. Even the
		// named Force cultists use ordinary PM_Weapon punches on attack.
		const int punch =
			!idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_MELEE1" ) ? 2 : 1;
		const int clip = animator.GetAnim( punch == 2 ? "BOTH_MELEE2" : "BOTH_MELEE1" );
		if ( clip ) {
			animator.PlayAnim( ANIMCHANNEL_TORSO, clip, now, 0 );
			spawnArgs.SetInt( "weaponUntil", jkx::InfantryWeaponUntilJK3MP( now, 400, jediEnhancementJK3MP ) );
			jkxWeaponMelee::PunchJK3MP( *this, eyes, viewAxis, punch );
		}
		return;
	}
	const idDict *definition = jkxWeaponFire::Definition( weapon );
	idVec3		  direction	 = aim - muzzle;
	if ( !definition || direction.Normalize( ) == 0 ) {
		return;
	}
	const jkx::weaponFireProfile_t profile = jkxWeaponFire::Profile( *this, weapon, alternate );
	jkx::InfantryAttackPoseJK3MP( animator, weapon, alternate );
	const bool					   grenade = jkx::InfantryGrenadeJK3MP( weapon, alternate );
	const idVec3 start = grenade ? jkxBoltProjectile::TraceSetStart( *this, muzzle, weapon, true ) : muzzle;
	bool						   fired   = false;
	for ( int i = 0; i < profile.numProjectiles; ++i ) {
		const float spread = jkx::InfantrySpreadJK3MP( weapon, i, profile.spread );
		idVec3		shot   = direction;
		if ( grenade ) {
			// WP_FlechetteAltFire uses the same upward arc as a player's shot.
			shot = jkxWeaponFire::Direction( direction.ToMat3( ), 0.0f, true, true, i );
		} else if ( spread > 0 ) {
			idAngles angles = direction.ToAngles( );
			angles.pitch += jk2::RandomFloat( gameLocal.random, -spread, spread );
			angles.yaw += jk2::RandomFloat( gameLocal.random, -spread, spread );
			shot = angles.ToForward( );
		}
		fired |= jkx::ShootJK3MP( *this, *definition, weapon, alternate, profile, start, shot );
	}
	if ( fired ) {
		spawnArgs.SetInt( "weaponUntil", jkx::InfantryWeaponUntilJK3MP( now, profile.fireTime, jediEnhancementJK3MP ) );
		weaponPresentation.Fired( *this, *definition, alternate, muzzle, direction.ToMat3( ) );
	}
}

bool jkxNPC::FireGrenadierJK3MP( idEntity *target ) {
	const int			now		= gameLocal.time;
	const jkx::weapon_t weapon	= jkxWeaponFire::Equipped( *this );
	const bool			thermal = weapon == jkx::weapon_t::WP_THERMAL;
	const bool					 forced	 = spawnArgs.GetBool( "force_fire" );
	const jkx::infantryRequest_t request =
		jkx::InfantryRequestJK3MP( forced, spawnArgs.GetBool( "dontFire" ), now, spawnArgs.GetInt( "shotTime" ),
								   target && jkx::ProtectedTargetJK3MP( *this, *target ) );
	if ( request == jkx::infantryRequest_t::None || ( thermal && spawnArgs.GetBool( "no_ranged_fire" ) ) ) {
		return false;
	}
	const bool alternate = spawnArgs.GetBool( "alt_fire" );
	const int  windup	 = jkx::GrenadierWindupJK3MP( thermal, now, spawnArgs.GetInt( "attackDebounceTime" ) );
	jkx::InfantryShotDelayJK3MP( spawnArgs, weapon, alternate );
	if ( request == jkx::infantryRequest_t::Suppressed ) {
		return false;
	}
	// NPC_ApplyScriptFlags adds ALT without clearing ATTACK.
	CheckAttackScript( );
	if ( health <= 0 || target != GetEnemy( ) || ( !forced && target && target->health <= 0 ) ||
		 weapon != jkxWeaponFire::Equipped( *this ) ) {
		return false;
	}
	if ( windup ) {
		// ShootThink consumes the request before PM_Weapon tests weaponTime.
		// A tap is stripped from last_ucmd. Do not invent a delayed projectile.
		spawnArgs.SetInt( "weaponUntil", now + windup );
		return true;
	}
	if ( now < spawnArgs.GetInt( "weaponUntil" ) ) {
		return true;
	}
	const idVec3 eyes	= jk2::ActorHeadSpot( *this );
	const idVec3 muzzle = jkxWeaponFire::CalcMuzzlePointMP( weapon, true, eyes, viewAxis );
	const idVec3 aim	= target && !forced ? jkx::ArenaSenseOrigin( *target ) : muzzle + viewAxis[ 0 ];
	if ( thermal ) {
		ShootInfantryJK3MP( weapon, alternate, false, eyes, muzzle, aim );
	} else {
		jkx::InfantryAttackPoseJK3MP( animator, weapon, alternate );
		// CG_FireWeapon plays the baton swing even on a miss. The
		// contact effect and impact sound belong to the victim.
		if ( const idDict *definition = jkxWeaponFire::Definition( weapon ) ) {
			weaponPresentation.Fired( *this, *definition, alternate, muzzle, viewAxis );
		}
		jkxWeaponFire::FireStunBatonMP( *this, eyes, viewAxis, viewAxis[ 0 ] );
		const int interval = jkxWeaponFire::Profile( *this, weapon, alternate ).fireTime;
		spawnArgs.SetInt( "weaponUntil", jkx::InfantryWeaponUntilJK3MP( now, interval, jediEnhancementJK3MP ) );
	}
	return true;
}
