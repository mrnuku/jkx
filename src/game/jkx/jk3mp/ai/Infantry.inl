#include "Infantry.h"
#include "BobaFett.h"
#include "../../weapon/WeaponMelee.h"

namespace jkx {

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
	shot->Launch( muzzle, direction, vec3_origin, 0, power );
	jkxWeaponFire::FinishProjectile( *shot, weapon );
	return true;
}

} // namespace jkx

bool jkxNPC::InfantryPatrolJK3MP( ) {
	const int now = gameLocal.time;
	if ( combat.fl.ignoreEnemies || spawnArgs.GetInt( "mind_trick_until" ) >= now ||
		 !spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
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
		idActor		&actor		= static_cast<idActor &>( *candidate );
		const idVec3 spot		= jkx::ArenaSenseOrigin( actor );
		const float	 distanceSq = ( spot - origin ).LengthSqr( );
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
		args.SetInt( "currentAim",
					 idMath::ClampInt( -30, args.GetInt( "aim", "3" ), args.GetInt( "currentAim" ) + change ) );
	}
	args.SetInt( "aimDebounce", now + 500 + ( 3 - skill ) * 100 + jk2::RandomInteger( gameLocal.random, 1001 ) );
}

static void InfantryShotDelayJK3MP( idDict &args, weapon_t weapon, bool alternate, int now, int skill ) {
	const infantryBurstMP_t burst = InfantryBurstJK3MP( weapon, alternate, skill );
	int						count = args.GetInt( "burstCount" );
	// ShootThink starts a burst with the first shot already fired. Its
	// sampled count is the number of additional shots before the pause.
	if ( burst.maximum ) {
		count = count ? count - 1
					  : burst.minimum + jk2::RandomInteger( gameLocal.random, burst.maximum - burst.minimum + 1 );
	} else {
		count = 0;
	}
	args.SetInt( "burstCount", count );
	args.SetInt( "shotTime", count ? now : now + burst.spacing );
}

} // namespace jkx

bool jkxNPC::InfantryBehaviorJK3MP( ) {
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	const bool			allied = jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player;
	if ( !jkx::InfantryWeaponJK3MP( weapon ) || ( !allied && jkx::ArenaNPCSide( *this ) != jkx::npcTeamMP_t::Enemy ) ||
		 ForcedMarch( ) || aifl.scripted || WaitingForOrder( ) ) {
		return false;
	}
	const char *kind = spawnArgs.GetString( "npc_class" );
	if ( idStr::Icmp( kind, "stormtrooper" ) && idStr::Icmp( kind, "swamptrooper" ) && idStr::Icmp( kind, "reborn" ) &&
		 idStr::Icmp( kind, "tusken" ) ) {
		return false;
	}
	const char *state = spawnArgs.GetString( "behavior" );
	if ( *state && idStr::Icmp( state, "bs_default" ) && idStr::Icmp( state, "bs_stand_guard" ) &&
		 idStr::Icmp( state, "bs_patrol" ) && idStr::Icmp( state, "bs_stand_and_shoot" ) &&
		 idStr::Icmp( state, "bs_hunt_and_kill" ) ) {
		return false;
	}
	const int now	 = gameLocal.time;
	idEntity *target = GetEnemy( );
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
		if ( !InfantryPatrolJK3MP( ) ) {
			UpdateGoalJK3MP( );
		}
		return true;
	}
	const int	 targetId = gameLocal.GetSpawnId( target );
	const idVec3 spot	  = jkx::ArenaSenseOrigin( *target );
	if ( spawnArgs.GetInt( "infantryTarget" ) != targetId ) {
		spawnArgs.SetInt( "infantryTarget", targetId );
		spawnArgs.SetInt( "lastClearShotTime", now );
		spawnArgs.SetInt( "lastSeenEnemyTime", now );
		spawnArgs.SetVector( "enemyLastSeenPos", spot );
		spawnArgs.Delete( "infantryScout" );
	}
	const int	 skill		= g_npcspskill.GetInteger( );
	const idVec3 eyes		= jk2::ActorHeadSpot( *this );
	idVec3		 delta		= spot - jkx::OutcastActorOrigin( *this );
	const float	 distanceSq = delta.LengthSqr( );
	delta.Normalize( );
	const bool facing	 = jkx::BobaFacingJK3MP( distanceSq, delta * viewAxis[ 0 ] );
	const bool rocket	 = weapon == jkx::weapon_t::WP_ROCKET_LAUNCHER;
	bool	   alternate = jkx::InfantryAlternateJK3MP( weapon, spawnArgs.GetBool( "alt_fire" ), distanceSq );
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
	if ( visible ) {
		spawnArgs.SetInt( "enemyLastSeenTime", now );
		spawnArgs.SetInt( "lastSeenEnemyTime", now );
		spawnArgs.SetVector( "enemyLastSeenPos", spot );
		if ( jkx::InfantryRocketUnsafeJK3MP( weapon, distanceSq ) ) {
			ally = true;
		} else if ( facing ) {
			trace_t trace;
			gameLocal.TracePoint( this, trace, muzzle, spot, MASK_SHOT_BOUNDINGBOX, this );
			idEntity  *hit	 = trace.fraction < 1 && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_WORLD
								   ? gameLocal.entities[ trace.c.entityNum ]
								   : NULL;
			const bool actor = hit && hit->IsType( idActor::Type );
			clear = jkx::InfantryClearJK3MP( hit == target || trace.fraction == 1,
											 actor && jkx::ArenaNPCSide( *hit ) == jkx::ArenaNPCSide( *this, true ),
											 hit && hit->fl.takedamage, hit && hit->spawnArgs.GetBool( "glass_pane" ),
											 hit ? hit->health : 0 );
			ally  = actor && jkx::ArenaNPCSide( *hit ) == jkx::ArenaNPCSide( *this );
			jkx::InfantryAimJK3MP( spawnArgs, clear ? 2 : 1, now, skill );
			if ( clear ) {
				spawnArgs.SetInt( "lastClearShotTime", now );
				spawnArgs.SetVector( "enemyLastSeenLocation", spot );
			}
		}
	} else if ( SharesPVS( *target ) ) {
		spawnArgs.SetInt( "enemyLastSeenTime", now );
		jkx::InfantryAimJK3MP( spawnArgs, -1, now, skill );
	}
	const bool scripted	 = move.goalEntity && move.moveCommand != MOVE_TO_ENEMY;
	const bool chase	 = spawnArgs.GetBool( "chaseEnemies", "1" ) && !spawnArgs.GetBool( "no_groups" ) &&
						   jkx::TimerDone( spawnArgs, "flee", now );
	int		   lastClear = spawnArgs.GetInt( "lastClearShotTime" );
	int		   lastSeen	 = spawnArgs.GetInt( "lastSeenEnemyTime" );
	idVec3	   lastSpot	 = spawnArgs.GetVector( "enemyLastSeenPos" );
	bool	   runner	 = false;
	int		   members	 = 1;
	if ( !clear && !spawnArgs.GetBool( "no_groups" ) && target->IsType( idActor::Type ) ) {
		// Share the most recent direct observation among active infantry
		// fighting the same opponent. Never carry it across a recycled slot.
		for ( idEntity *member = gameLocal.spawnedEntities.Next( ); member; member = member->spawnNode.Next( ) ) {
			if ( member == this || member->health <= 0 || !member->IsType( jkxNPC::Type ) ||
				 member->GetInstance( ) != GetInstance( ) || member->spawnArgs.GetInt( "infantryTarget" ) != targetId ||
				 static_cast<jkxNPC *>( member )->GetEnemy( ) != target || member->spawnArgs.GetBool( "no_groups" ) ||
				 jkx::ArenaNPCSide( *member ) != jkx::ArenaNPCSide( *this ) ) {
				continue;
			}
			++members;
			lastClear = Max( lastClear, member->spawnArgs.GetInt( "lastClearShotTime" ) );
			if ( member->spawnArgs.GetInt( "lastSeenEnemyTime" ) > lastSeen ) {
				lastSeen = member->spawnArgs.GetInt( "lastSeenEnemyTime" );
				lastSpot = member->spawnArgs.GetVector( "enemyLastSeenPos" );
			}
			runner |= member->spawnArgs.GetBool( "infantryScout" );
		}
	}
	bool scout = spawnArgs.GetBool( "infantryScout" );
	if ( scout && ( clear || !chase ) ) {
		if ( !scripted ) {
			StopMove( MOVE_STATUS_DONE );
		}
		scout = false;
	} else if ( !scout && !runner && jkx::InfantryScoutJK3MP( chase, scripted, clear, now - lastClear ) &&
				jkx::TimerDone( spawnArgs, "roamTime", now ) && target->IsType( idActor::Type ) ) {
		const bool lost = now - lastSeen > 10000;
		if ( lost || !jk2::RandomInteger( gameLocal.random, members + 1 ) ) {
			// ST_TrackEnemy searches the last sighting. ST_HuntEnemy uses
			// the enemy itself when a scout cannot obtain a combat point.
			const int hold = lost ? 500 + jk2::RandomInteger( gameLocal.random, 1001 )
								  : 250 + jk2::RandomInteger( gameLocal.random, 751 );
			spawnArgs.SetInt( "stick", now + hold );
			spawnArgs.Delete( "stand" );
			spawnArgs.SetInt( "scoutTime", now + hold + 5000 + jk2::RandomInteger( gameLocal.random, 5001 ) );
			spawnArgs.SetInt( "attackDelay", now + ( lost ? 1000 + jk2::RandomInteger( gameLocal.random, 1001 )
														  : 250 + jk2::RandomInteger( gameLocal.random, 251 ) ) );
			spawnArgs.SetBool( "trackLastSpot", lost );
			spawnArgs.SetVector( "trackPosition",
								 lastSpot - jkx::ArenaSenseOrigin( *target ) + target->GetPhysics( )->GetOrigin( ) );
			scout = true;
		}
	}
	spawnArgs.SetBool( "infantryScout", scout );
	const bool recovering = rocket && now < spawnArgs.GetInt( "weaponUntil" );
	if ( recovering ) {
		// During launcher recovery the current goal is retained without a movement command.
		if ( !clear ) {
			spawnArgs.Delete( "weaponUntil" );
		} else {
			spawnArgs.SetInt( "attackDelay", now + 3000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		}
	} else if ( scout && !scripted && jkx::TimerDone( spawnArgs, "stick", now ) && CanMove( ) ) {
		if ( spawnArgs.GetBool( "trackLastSpot" ) ) {
			const idVec3 destination = spawnArgs.GetVector( "trackPosition" );
			if ( ( destination - physicsObj.GetOrigin( ) ).LengthSqr( ) <= 16 * 16 ) {
				spawnArgs.SetBool( "infantryScout", false );
				StopMove( MOVE_STATUS_DONE );
			} else {
				MoveTo( destination, 16 );
			}
		} else {
			MoveToEnemy( );
		}
	} else {
		UpdateGoalJK3MP( );
	}
	if ( visible || ( !scout && SharesPVS( *target ) ) ) {
		TurnToward( spot );
	}
	if ( recovering ) {
		return true;
	}
	idVec3 aim = spot;
	if ( !clear ) {
		// ST_CheckFireState only permits covering fire for another runner.
		const int seen = spawnArgs.GetInt( "enemyLastSeenTime" );
		if ( !runner || scout || ally || !facing || !physicsObj.GetLinearVelocity( ).Compare( vec3_origin ) ||
			 seen <= 0 || now - lastSeen >= 10000 || now - seen >= 10000 ||
			 jk2::RandomInteger( gameLocal.random, 11 ) || !spawnArgs.GetVector( "enemyLastSeenLocation", "", aim ) ) {
			return true;
		}
		trace_t trace;
		gameLocal.TracePoint( this, trace, muzzle, muzzle + viewAxis[ 0 ] * 8192, MASK_SHOT_BOUNDINGBOX, this );
		const bool explosive =
			rocket || weapon == jkx::weapon_t::WP_FLECHETTE || ( weapon == jkx::weapon_t::WP_REPEATER && alternate );
		if ( !jkx::BobaSuppressJK3MP( explosive, Max( now - lastSeen, now - seen ),
									  ( trace.endpos - muzzle ).LengthSqr( ), ( trace.endpos - aim ).LengthSqr( ) ) ) {
			return true;
		}
		TurnToward( aim );
	}
	idEntity *opponent = target->IsType( idAI::Type ) ? static_cast<idAI *>( target )->GetEnemy( ) : NULL;
	if ( spawnArgs.GetBool( "dontFire" ) || jkx::ProtectedTargetJK3MP( *this, *target ) ||
		 ( opponent && jkxWeaponFire::Equipped( *target ) == jkx::weapon_t::WP_SABER &&
		   jkxWeaponFire::Equipped( *opponent ) == jkx::weapon_t::WP_SABER ) ||
		 now < spawnArgs.GetInt( "weaponUntil" ) || now < spawnArgs.GetInt( "shotTime" ) ||
		 !jkx::TimerDone( spawnArgs, "attackDelay", now ) ) {
		return true;
	}
	const bool guided =
		jkx::InfantryGuideJK3MP( weapon, move.fl.moving, skill ) && !jk2::RandomInteger( gameLocal.random, 4 );
	if ( guided ) {
		// ALT replaces ATTACK for this shot only. NPC_CheckAttackScript tests ATTACK.
		alternate = true;
	} else {
		CheckAttackScript( );
	}
	ShootInfantryJK3MP( weapon, alternate, guided, eyes, muzzle, aim );
	return true;
}

void jkxNPC::ShootInfantryJK3MP( jkx::weapon_t weapon, bool alternate, bool guided, const idVec3 &eyes,
								 const idVec3 &muzzle, const idVec3 &aim ) {
	const int now	= gameLocal.time;
	const int skill = g_npcspskill.GetInteger( );
	if ( weapon == jkx::weapon_t::WP_MELEE ) {
		// The shipped arena sends unarmed Reborn to ST_Default. Even the
		// named Force cultists use ordinary PM_Weapon punches on attack.
		const int punch =
			!idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_MELEE1" ) ? 2 : 1;
		const int clip = animator.GetAnim( punch == 2 ? "BOTH_MELEE2" : "BOTH_MELEE1" );
		if ( clip ) {
			animator.PlayAnim( ANIMCHANNEL_TORSO, clip, now, 0 );
			spawnArgs.SetInt( "weaponUntil", now + 400 );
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
	bool						   fired   = false;
	for ( int i = 0; i < profile.numProjectiles; ++i ) {
		const float spread = jkx::InfantrySpreadJK3MP( weapon, i, profile.spread );
		idVec3		shot   = direction;
		if ( spread > 0 ) {
			idAngles angles = direction.ToAngles( );
			angles.pitch += jk2::RandomFloat( gameLocal.random, -spread, spread );
			angles.yaw += jk2::RandomFloat( gameLocal.random, -spread, spread );
			shot = angles.ToForward( );
		}
		fired |= jkx::ShootJK3MP( *this, *definition, weapon, alternate, profile, muzzle, shot );
	}
	if ( fired ) {
		jkx::InfantryShotDelayJK3MP( spawnArgs, weapon, alternate, now, skill );
		spawnArgs.SetInt( "weaponUntil",
						  now + ( guided ? 1000 + jk2::RandomInteger( gameLocal.random, 1501 ) : profile.fireTime ) );
		const bool pistol = weapon == jkx::weapon_t::WP_BLASTER_PISTOL || weapon == jkx::weapon_t::WP_BRYAR_PISTOL;
		const int  clip	  = animator.GetAnim( pistol ? "BOTH_ATTACK2" : "BOTH_ATTACK3" );
		if ( clip ) {
			animator.PlayAnim( ANIMCHANNEL_TORSO, clip, now, 0 );
		}
		weaponPresentation.Fired( *this, *definition, alternate, muzzle, direction.ToMat3( ) );
	}
}
