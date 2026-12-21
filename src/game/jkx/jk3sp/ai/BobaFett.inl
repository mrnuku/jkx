#include "../../ai/JediTactics.h"
#include "../weapon/MissileSpeed.h"

// Academy AI_BobaFett.cpp. Tactical state lives with the actor, including
// deadlines and encounter count. Movement and projectile creation stay native.
// NPC_spawn sets FL_UNDYING. The SDK's undying flag would prevent even
// nonlethal hits and make the low-health retreat unreachable.
void jkxStormtrooper::AdjustHealthByDamage( int damage ) {
	if ( damage >= health && health > 0 && AcademyBehavior( ) && spawnArgs.GetBool( "boba_undying" ) &&
		 !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" ) ) {
		damage = health - 1;
	}
	jkxNPC::AdjustHealthByDamage( damage );
}

bool jkxStormtrooper::BobaPoint( bool sniper, bool respawn ) {
	const int	 flag		  = sniper ? 32 : 2; // CPF_SNIPE / CPF_FLEE
	const idVec3 from		  = respawn ? GetEnemy( )->GetPhysics( )->GetOrigin( ) : physicsObj.GetOrigin( );
	const int	 samples	  = respawn && !spawnArgs.GetString( "source_death_script" )[ 0 ]
									? spawnArgs.GetInt( "averageEnemyDirectionSamples" )
									: 0;
	idVec3		 predicted	  = from;
	if ( samples ) {
		predicted += spawnArgs.GetVector( "averageEnemyDirection" ) * ( 1000.0f / samples );
	}
	float		 bestDistance  = idMath::INFINITY;
	bool		 bestPredicted = false;
	idEntity	*best		  = NULL;
	int			 bestArea	  = 0;
	idVec3		 goal;
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		// NPC_CollectCombatPoints excludes even our own occupied perch.
		if ( sniper && gameLocal.GetSpawnId( point ) == spawnArgs.GetInt( "cp_point" ) ) {
			continue;
		}
		if ( !point->spawnArgs.GetBool( "combat_point" ) || !( point->spawnArgs.GetInt( "spawnflags" ) & flag ) ) {
			continue;
		}
		idVec3 dest;
		int	   area = 0;
		int	   cost = 0;
		if ( respawn ) {
			idEntityPtr<idEntity> owner;
			owner.SetSpawnId( point->spawnArgs.GetInt( "cp_occupant" ) );
			if ( ( owner.GetEntity( ) && owner.GetEntity( ) != this ) || !CombatPointDestination( *point, dest ) ) {
				continue;
			}
			// CombatPointDestination samples the floor at the centre. Settle
			// the whole hull from the authored marker on slopes and stairs.
			trace_t		 floor;
			const idVec3 fromMarker = point->GetPhysics( )->GetOrigin( );
			gameLocal.TraceBounds( this, floor, fromMarker, dest + physicsObj.GetGravityNormal( ),
								   physicsObj.GetBounds( ), MASK_MONSTERSOLID, this );
			if ( floor.fraction <= 0 || floor.fraction >= 1 || floor.c.normal.z < 0.7f ||
				 ( floor.c.entityNum != ENTITYNUM_WORLD && gameLocal.GetTraceEntity( floor ) &&
				   gameLocal.GetTraceEntity( floor )->IsType( idActor::Type ) ) ) {
				if ( DebugActions( ) ) {
					gameLocal.Printf( "JK3_BOBA_REJECT actor=%s goal=%s floor=%.3f normal=%s\n", GetName( ),
									  point->GetName( ), floor.fraction, floor.c.normal.ToString( ) );
				}
				continue;
			}
			dest = floor.endpos - 0.25f * physicsObj.GetGravityNormal( );
			trace_t clearance;
			gameLocal.TraceBounds( this, clearance, dest, dest, physicsObj.GetBounds( ), MASK_MONSTERSOLID, this );
			if ( clearance.fraction < 1 ) {
				continue;
			}
		} else if ( !RouteToFreePoint( *point, dest, area, cost ) ) {
			continue;
		}
		if ( sniper ) {
			trace_t line;
			gameLocal.TracePoint( this, line, dest + GetEyePosition( ) - physicsObj.GetOrigin( ),
								  enemy.lastKnownPosition, MASK_OPAQUE, this );
			if ( line.fraction < 1 && gameLocal.GetTraceEntity( line ) != GetEnemy( ) ) {
				continue;
			}
		}
		const idVec3 marker		= point->GetPhysics( )->GetOrigin( );
		const float	 projected	= ( marker - predicted ).ToVec2( ).LengthSqr( );
		const bool	 predictive = samples > 0 && projected < 2048 * 2048;
		const float	 distance	= predictive ? projected : ( marker - from ).ToVec2( ).LengthSqr( );
		if ( jkx::BobaBetterPoint( distance, predictive, bestDistance, bestPredicted ) ) {
			bestPredicted = predictive;
			bestArea	 = area;
			bestDistance = distance;
			goal		 = dest;
			best		 = point;
		}
	}
	if ( !best ) {
		return false;
	}
	if ( !respawn && !StartMove( MOVE_TO_POSITION, goal, bestArea, best, NULL, sniper ? 20 : 8 ) ) {
		return false;
	}
	if ( spawnArgs.GetInt( "cp_point" ) != gameLocal.GetSpawnId( best ) ) {
		ReleaseCombatPoint( );
	}
	if ( !sniper ) {
		spawnArgs.Delete( "bobaPerch" );
		spawnArgs.Delete( "PickNewSniperPoint" );
	}
	if ( respawn ) {
		StopMove( MOVE_STATUS_DONE );
		SetOrigin( goal );
		ClearPathAfterRelocation( );
		health = spawnArgs.GetInt( "health" );
		spawnArgs.SetInt( "bobaCount", 1 + spawnArgs.GetInt( "bobaCount" ) );
		spawnArgs.Delete( "bobaFlee" );
		spawnArgs.Delete( "Boba_TacticsSelect" );
		spawnArgs.Delete( "averageEnemyDirection" );
		spawnArgs.Delete( "averageEnemyDirectionSamples" );
	}
	if ( sniper ) {
		spawnArgs.SetVector( "bobaPerch", goal );
		spawnArgs.Delete( "bobaArrived" );
		spawnArgs.Delete( "perchBlocked" );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JK3_BOBA_POINT actor=%s goal=%s respawn=%d sniper=%d health=%d\n", GetName( ),
						  best->GetName( ), respawn, sniper, health );
	}
	best->spawnArgs.SetInt( "cp_occupant", gameLocal.GetSpawnId( this ) );
	spawnArgs.SetInt( "cp_point", gameLocal.GetSpawnId( best ) );
	spawnArgs.SetInt( "cp_enemy", gameLocal.GetSpawnId( GetEnemy( ) ) );
	return true;
}

void jkxStormtrooper::Event_BobaRespawn( ) {
	if ( !spawnArgs.GetInt( "bobaFlee" ) || health <= 0 ) {
		return;
	}
	const int remaining = spawnArgs.GetInt( "bobaFlee" ) - gameLocal.time;
	if ( remaining > 3000 && GetEnemy( ) && GetEnemy( )->health > 0 && !aifl.scripted ) {
		idVec3 direction  = GetEnemy( )->GetPhysics( )->GetLinearVelocity( );
		int	   nextSample = USERCMD_MSEC;
		if ( direction.Normalize( ) > 10 ) {
			spawnArgs.SetVector( "averageEnemyDirection", spawnArgs.GetVector( "averageEnemyDirection" ) + direction );
			spawnArgs.SetInt( "averageEnemyDirectionSamples", spawnArgs.GetInt( "averageEnemyDirectionSamples" ) + 1 );
			nextSample = DecisionDelay( 500, 1000 );
		}
		PostEventMS( &AI_BobaRespawn, nextSample );
		return;
	}
	if ( remaining > 0 ) {
		PostEventMS( &AI_BobaRespawn, remaining );
		return;
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JK3_BOBA_RETURN actor=%s enemy=%s scripted=%d\n", GetName( ),
						  GetEnemy( ) ? GetEnemy( )->GetName( ) : "none", int( aifl.scripted ) );
	}
	if ( !GetEnemy( ) || GetEnemy( )->health <= 0 || aifl.scripted || !BobaPoint( false, true ) ) {
		spawnArgs.SetInt( "bobaRetry", gameLocal.time + 1000 );
		ReleaseCombatPoint( );
		spawnArgs.Delete( "bobaFlee" );
	}
	Show( );
}

stateResult_t jkxStormtrooper::State_BobaFlame( const stateParms_t &parms ) {
	if ( !jkx::TimerDone( spawnArgs, "flameTime", gameLocal.time ) && GetEnemy( ) && GetEnemy( )->health > 0 &&
		 health > 0 && !aifl.scripted && !CinematicOwnsBehavior( ) && !spawnArgs.GetBool( "weapon_none" ) ) {
		return SRESULT_WAIT;
	}
	spawnArgs.Delete( "flameTime" );
	StopSound( SND_CHANNEL_WEAPON, false );
	SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 3 );
	return SRESULT_DONE;
}

void jkxStormtrooper::BobaFireFlameThrower( ) {
	if ( gameLocal.time < spawnArgs.GetInt( "nextFlameTrace" ) ) {
		return;
	}
	spawnArgs.SetInt( "nextFlameTrace", gameLocal.time + 100 );
	const int	 damage	 = DecisionDelay( 1, 5 );
	const idVec3 start	 = physicsObj.GetOrigin( ) + idVec3( 0, 0, 40 );
	idVec3		 forward = viewAxis[ 0 ];
	forward.z			 = 0;
	forward.Normalize( );
	trace_t trace;
	gameLocal.TraceBounds( this, trace, start, start + forward * 150, physicsObj.GetBounds( ), MASK_SHOT_BOUNDINGBOX,
						   this );
	idEntity *hit = gameLocal.GetTraceEntity( trace );
	if ( hit && hit->fl.takedamage ) {
		hit->Damage( this, this, forward, "damage_boba_flame", float( damage ), INVALID_JOINT );
		if ( hit->health > 0 && hit->IsType( idActor::Type ) ) {
			hit->GetPhysics( )->SetLinearVelocity( hit->GetPhysics( )->GetLinearVelocity( ) + forward * 30 );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_FLAME actor=%s hit=%s damage=%d t=%d pose=%s\n", GetName( ), hit->GetName( ), damage,
							  gameLocal.time, animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
		}
	}
}

void jkxStormtrooper::BobaTacticsSelect( float distance, int count ) {
	const int now = gameLocal.time;
	spawnArgs.SetInt( "Boba_TacticsSelect", now + DecisionDelay( 8000, 15000 ) );
	const char *attack = "e11";
	if ( distance < 128 ) {
		if ( jkx::TimerDone( spawnArgs, "nextFlameDelay", now ) ) {
			spawnArgs.SetInt( "flameTime", now + 3000 );
			spawnArgs.SetInt( "nextFlameDelay", now + 6000 );
			StopMove( MOVE_STATUS_DONE );
			SetAnimState( ANIMCHANNEL_TORSO, "Torso_Flame", 0 );
			PlayCycle( ANIMCHANNEL_TORSO, "BOTH_FORCELIGHTNING_HOLD", 0 );
			StartSound( "snd_flame", SND_CHANNEL_WEAPON, 0, false, NULL );
		}
	} else if ( now - enemy.lastVisibleTime >= 1000 && DecisionDelay( 0, count ) > 0 &&
				jkx::TimerDone( spawnArgs, "Boba_NoSniperTime", now ) && spawnArgs.GetBool( "owns_disruptor" ) &&
				BobaPoint( true, false ) ) {
		attack = "disruptor";
		spawnArgs.SetInt( "PickNewSniperPoint", now + DecisionDelay( 15000, 25000 ) );
		spawnArgs.SetInt( "Boba_NoSniperTime", now + 120000 );
		spawnArgs.SetInt( "Boba_TacticsSelect", now + DecisionDelay( 35000, 45000 ) );
	} else if ( jkx::BobaRocketRange( distance ) && DecisionDelay( 0, count ) > 0 &&
				spawnArgs.GetBool( "owns_rocket_launcher" ) ) {
		attack = "rocket";
	}
	if ( idStr::Icmp( attack, "disruptor" ) && spawnArgs.FindKey( "bobaPerch" ) ) {
		ReleaseCombatPoint( );
		spawnArgs.Delete( "bobaPerch" );
		spawnArgs.Delete( "PickNewSniperPoint" );
		if ( move.moveCommand == MOVE_TO_POSITION ) {
			StopMove( MOVE_STATUS_DONE );
		}
	}
	if ( idStr::Icmp( attack, spawnArgs.GetString( "weapon_attack" ) ) ) {
		spawnArgs.Delete( "bobaFireDelay" );
		spawnArgs.Set( "weapon_attack", attack );
		SetAlternateFire( false );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JK3_BOBA actor=%s count=%d weapon=%s flame=%d t=%d\n", GetName( ), count, attack,
						  spawnArgs.GetInt( "flameTime" ), now );
	}
}

// Jedi_FaceEnemy leads from eye to eye. Use the same sample for facing
// and for the shot so the SDK trajectory solver does not lead it again.
bool jkxStormtrooper::BobaFaceEnemy( idActor &target, jkx::weapon_t weapon, bool alternate, idVec3 &direction ) {
	if ( !BobaReceiver( ) || &target != GetEnemy( ) || weapon != jkxWeaponFire::Equipped( *this ) ) {
		return false;
	}
	const float speed = jkx::BobaLeadSpeed( weapon, alternate, health, spawnArgs.GetInt( "health" ),
											jkx::TimerDone( spawnArgs, "flameTime", gameLocal.time ) );
	if ( speed == 0.0f ) {
		return false;
	}
	const idVec3 eyes	= GetEyePosition( );
	idVec3		 point	= target.GetEyePosition( );
	const float	 travel = ( point - eyes ).Length( ) / speed;
	point +=
		target.GetPhysics( )->GetLinearVelocity( ) * ( travel * jk2::RandomFloat( gameLocal.random, 0.95f, 1.25f ) );
	direction = point - eyes;
	if ( direction.Normalize( ) == 0.0f ) {
		return false;
	}
	TurnToward( point );
	return true;
}

bool jkxStormtrooper::BobaReceiver( ) const {
	return AcademyBehavior( ) && health > 0 && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" ) &&
		   !IsHidden( ) && !aifl.scripted && !CinematicOwnsBehavior( ) && !ForcedMarch( ) && !leader &&
		   !spawnArgs.GetBool( "playerControlled" ) && !spawnArgs.FindKey( "staffFall" ) &&
		   !spawnArgs.GetInt( "navgoal_riding_goal" );
}

// G_Throw precedes WP_ForceKnockdown. Avoiding the fall doesn't undo the shove.
void jkxStormtrooper::ReceiveBobaThrow( idActor &caster, bool pull, int rank ) {
	idVec3		dir		 = physicsObj.GetOrigin( ) - caster.GetPhysics( )->GetOrigin( );
	const float distance = dir.Normalize( );
	if ( pull ) {
		dir = -dir;
	}
	const float strength = jk2::JediThrowStrength( pull, rank, distance );
	const float mass	 = spawnArgs.GetFloat( "physicsBounce" );
	const float speed	 = g_knockback.GetFloat( ) * strength / ( mass > 0 ? mass : 200 );
	idVec3		impulse	 = dir * speed;
	if ( g_gravity.GetFloat( ) > 0 ) {
		impulse *= 0.8f;
		if ( physicsObj.OnGround( ) ) {
			impulse.z = dir.z * speed * 1.5f;
		}
	}
	if ( physicsObj.OnGround( ) ) {
		impulse.z = Max( impulse.z, strength - physicsObj.GetLinearVelocity( ).z );
	}
	physicsObj.ApplyImpulse( 0, physicsObj.GetOrigin( ), impulse * physicsObj.GetMass( ) );
	spawnArgs.SetInt( "forcePushTime", gameLocal.time + 600 );
	StaffKnockdown( *this, dir, true );
}

bool jkxStormtrooper::BobaStopKnockdown( const idVec3 &direction, bool force ) {
	if ( !BobaReceiver( ) ) {
		return false;
	}
	if ( move.moveType == MOVETYPE_FLY ) {
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_BOBA_COUNTER actor=%s flying=1\n", GetName( ) );
		}
		return true;
	}
	const int				  strafeTime = DecisionDelay( 1000, 2000 );
	const int				  evade		 = DecisionDelay( 0, 2 );
	const int				  choice	 = DecisionDelay( 0, 1 );
	const jkx::bobaResponse_t response	 = jkx::BobaResponse( force, evade, choice );
	idVec3					  dir		 = direction;
	dir.Normalize( );
	const idMat3 yaw  = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToMat3( );
	const int	 side = jkx::BobaDirection( dir * yaw[ 0 ], -dir * yaw[ 1 ] );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JK3_BOBA_COUNTER actor=%s force=%d side=%d evade=%d choice=%d duration=%d\n", GetName( ),
						  force, side, evade, choice, strafeTime );
	}
	if ( response == jkx::bobaResponse_t::Fall ) {
		return false;
	}
	if ( spawnArgs.FindKey( "specialistClip" ) ) {
		// A repeated evasion request cannot rebind the active reaction.
		// In particular, do not release an existing roll's crouch hull.
		return true;
	}
	if ( response == jkx::bobaResponse_t::Resist ) {
		StartReaction( "BOTH_RESISTPUSH" );
		return true;
	}
	const bool	 roll	  = response == jkx::bobaResponse_t::Roll;
	const char	*suffix[] = { "F", "B", "L", "R" };
	const idVec3 axes[]	  = { yaw[ 0 ], -yaw[ 0 ], yaw[ 1 ], -yaw[ 1 ] };
	if ( !physicsObj.OnGround( ) ) {
		return true;
	}
	if ( roll ) {
		// Hull replacement returns the legs to idle, so claim the clip afterwards.
		SetCombatPointCrouch( true );
	}
	const idStr clip = va( "BOTH_%s_%s", roll ? "ROLL" : "FLIP", suffix[ side ] );
	if ( !StartReaction( clip ) ) {
		if ( roll ) {
			SetCombatPointCrouch( false );
		}
		return false;
	}
	const int now = gameLocal.time;
	if ( roll ) {
		spawnArgs.SetInt( "duck", now + strafeTime );
		spawnArgs.SetBool( "bobaRolling", true );
	}
	spawnArgs.SetInt( "bobaEvadeUntil", now + strafeTime );
	spawnArgs.SetVector( "bobaEvadeDirection", axes[ side ] );
	idVec3 velocity = physicsObj.GetLinearVelocity( );
	if ( roll ) {
		physicsObj.ApplyImpulse( 0, physicsObj.GetOrigin( ), axes[ side ] * ( 200 * physicsObj.GetMass( ) ) );
	} else {
		velocity += axes[ side ] * 100;
		velocity.z += 280;
		physicsObj.SetLinearVelocity( velocity );
	}
	return true;
}

bool jkxStormtrooper::BobaUpdate( ) {
	if ( idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" ) || spawnArgs.GetBool( "weapon_none" ) ||
		 spawnArgs.GetInt( "navgoal_riding_goal" ) ) {
		return false;
	}
	const int now	= gameLocal.time;
	const int count = spawnArgs.GetInt( "bobaCount" );
	if ( now < spawnArgs.GetInt( "bobaEvadeUntil" ) && !IsHoldingPosition( ) && RangedChaseEnabled( ) ) {
		if ( physicsObj.OnGround( ) && !move.fl.moving ) {
			const float distance =
				spawnArgs.GetFloat( "runSpeed", "300" ) * MS2SEC( spawnArgs.GetInt( "bobaEvadeUntil" ) - now );
			MoveTo( physicsObj.GetOrigin( ) + spawnArgs.GetVector( "bobaEvadeDirection" ) * distance, 8 );
		}
		TurnToward( enemy.lastKnownPosition );
		return true;
	}
	TurnToward( enemy.lastKnownPosition );
	if ( health < spawnArgs.GetInt( "health" ) / 10 && !spawnArgs.GetInt( "bobaFlee" ) &&
		 now >= spawnArgs.GetInt( "bobaRetry" ) ) {
		if ( BobaPoint( false, false ) ) {
			spawnArgs.SetInt( "bobaFlee", now + DecisionDelay( 5000, 10000 ) + jkx::BobaFleeBonus( count ) );
		} else {
			spawnArgs.SetInt( "bobaRetry", now + 1000 );
		}
	}
	const int flee = spawnArgs.GetInt( "bobaFlee" );
	if ( flee &&
		 ( now - enemy.lastVisibleTime >= 10000 || ( move.moveDest - physicsObj.GetOrigin( ) ).LengthSqr( ) < 2500 ) ) {
		if ( !IsHidden( ) ) {
			if ( spawnArgs.GetInt( "jetPackTime" ) ) {
				FlyStopJK3( );
			}
			Hide( );
			PostEventMS( &AI_BobaRespawn, 0 );
		}
		return true;
	}
	const float distance = ( enemy.lastKnownPosition - physicsObj.GetOrigin( ) ).Length( );
	if ( !flee && jkx::TimerDone( spawnArgs, "Boba_TacticsSelect", now ) ) {
		BobaTacticsSelect( distance, count );
	}
	if ( spawnArgs.GetInt( "flameTime" ) ) {
		if ( torsoAnim.GetStateThread( ).CurrentStateIs( "Torso_Flame" ) ) {
			if ( !jkx::TimerDone( spawnArgs, "flameTime", now ) ) {
				JetEffect( *this, "flamethrower", DebugActions( ) );
				BobaFireFlameThrower( );
			}
			return true;
		}
		spawnArgs.Delete( "flameTime" );
		StopSound( SND_CHANNEL_WEAPON, false );
	}
	if ( !flee && spawnArgs.FindKey( "bobaPerch" ) ) {
		idEntityPtr<idEntity> point;
		point.SetSpawnId( spawnArgs.GetInt( "cp_point" ) );
		const bool valid = point.GetEntity( ) &&
						   spawnArgs.GetInt( "cp_enemy" ) == gameLocal.GetSpawnId( GetEnemy( ) ) &&
						   point.GetEntity( )->spawnArgs.GetInt( "cp_occupant" ) == gameLocal.GetSpawnId( this );
		if ( !valid || jkx::TimerDone( spawnArgs, "PickNewSniperPoint", now ) ) {
			spawnArgs.SetInt( "PickNewSniperPoint", now + DecisionDelay( 15000, 25000 ) );
			if ( !BobaPoint( true, false ) && !valid ) {
				spawnArgs.Delete( "Boba_TacticsSelect" );
				return true;
			}
		}
		const idVec3 perch = spawnArgs.GetVector( "bobaPerch" );
		const float	 range = ( perch - physicsObj.GetOrigin( ) ).Length( );
		if ( DebugActions( ) && range < 50 && !spawnArgs.GetBool( "bobaArrived" ) ) {
			gameLocal.Printf( "JK3_BOBA_PERCH actor=%s range=%.1f t=%d until=%d\n", GetName( ), range, now,
							  spawnArgs.GetInt( "PickNewSniperPoint" ) );
			spawnArgs.SetBool( "bobaArrived", true );
		}
		if ( range > 20 && !move.fl.moving && !IsHoldingPosition( ) && RangedChaseEnabled( ) ) {
			MoveTo( perch, 20 );
		}
		if ( !move.fl.moving || !move.fl.blocked ) {
			spawnArgs.Delete( "perchBlocked" );
		} else if ( !spawnArgs.FindKey( "perchBlocked" ) ) {
			spawnArgs.SetInt( "perchBlocked", now );
		} else if ( now - spawnArgs.GetInt( "perchBlocked" ) > 3000 && CheckJetJump( false, &perch ) ) {
			spawnArgs.Delete( "perchBlocked" );
			return true;
		}
		if ( !jkx::BobaSniperReady( range, now - enemy.lastVisibleTime ) ) {
			return true;
		}
	} else if ( !flee && CheckJetJump( false ) ) {
		return true;
	}
	if ( !flee && !spawnArgs.FindKey( "bobaPerch" ) && !physicsObj.OnGround( ) && !spawnArgs.GetInt( "jetPackTime" ) &&
		 physicsObj.GetLinearVelocity( ).z > 0 && jkx::TimerDone( spawnArgs, "jetRecharge", now ) &&
		 !DecisionDelay( 0, 10 ) ) {
		FlyStartJK3( DecisionDelay( 3000, 10000 ) );
	}
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	if ( !flee && weapon != jkx::weapon_t::WP_DISRUPTOR && !IsHoldingPosition( ) && RangedChaseEnabled( ) &&
		 ( !enemy.fl.visible || distance > 256 ) && move.moveCommand != MOVE_TO_ENEMY ) {
		MoveToEnemy( );
	}
	if ( weapon == jkx::weapon_t::WP_BLASTER && jkx::TimerDone( spawnArgs, "nextBlasterAltFireDecide", now ) ) {
		const bool alt = DecisionDelay( 0, count * 2 + 3 ) > 2;
		SetAlternateFire( alt );
		spawnArgs.SetInt( "nextBlasterAltFireDecide",
						  now + ( alt ? DecisionDelay( 3000, 8000 ) : DecisionDelay( 2000, 5000 ) ) );
	}
	if ( now - enemy.lastVisibleTime < 1000 && jkx::TimerDone( spawnArgs, "nextAttackDelay", now ) &&
		 ( weapon != jkx::weapon_t::WP_ROCKET_LAUNCHER || distance > 400 ) ) {
		UpdateAction( );
	}
	return true;
}
