// Copyright (C) 2026 JKX
#include "../../sp/ai/NavigationJump.h"

// NPC_spawn supplies SCF_NAV_CAN_JUMP independently of the current
// animation, retry window and floor contact checked by NPC_CanTryJump.
bool jkxNPC::CanJumpEdgeJK3( ) const {
	const char *kind = spawnArgs.GetString( "npc_class" );
	return AcademyBehavior( ) &&
		   ( spawnArgs.GetBool( "nav_can_jump" ) || spawnArgs.GetInt( "force_jump_level" ) > 0 ||
			 IsType( jkxHowler::Type ) || !idStr::Icmp( kind, "bobafett" ) || !idStr::Icmp( kind, "rockettrooper" ) );
}

void jkxNPC::ClearJumpEdgeJK3( ) {
	// Hold a flight-only point through backup and launch. Script orders
	// can already have replaced it before the jump is cancelled.
	const int jumpPoint = spawnArgs.GetInt( "jetJumpPoint" );
	if ( jumpPoint ) {
		if ( jumpPoint == spawnArgs.GetInt( "cp_point" ) ) {
			ReleaseCombatPoint( );
		}
		spawnArgs.Delete( "jetJumpPoint" );
	}
	if ( spawnArgs.FindKey( "waypointJumpBackup" ) ) {
		if ( !aifl.scripted ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "waypointJumpBackup" );
	}
	if ( spawnArgs.FindKey( "waypointJumpTime" ) ) {
		if ( legsAnim.GetStateThread( ).CurrentStateIs( "JumpAnim" ) ) {
			SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		}
		if ( torsoAnim.GetStateThread( ).CurrentStateIs( "JumpAnim" ) ) {
			SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
		}
		spawnArgs.Delete( "waypointJumpTime" );
	}
	spawnArgs.Delete( "waypointJumpDest" );
	spawnArgs.Delete( "waypointJumpTarget" );
	spawnArgs.Delete( "waypointJumpHilt" );
}

bool jkxNPC::UpdateJumpEdgeJK3( ) {
	const int backup = spawnArgs.GetInt( "waypointJumpBackup" );
	if ( !backup && !spawnArgs.FindKey( "waypointJumpTime" ) ) {
		return false;
	}
	const idVec3 destination = spawnArgs.GetVector( "waypointJumpDest" );
	if ( aifl.dead || !CanJumpEdgeJK3( ) || spawnArgs.GetBool( "no_acrobatics" ) ) {
		ClearJumpEdgeJK3( );
		return false;
	}
	if ( !backup && spawnArgs.GetInt( "jetPackTime" ) &&
		 animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) <= gameLocal.time ) {
		// Once the launch pose ends, hovering owns motion. Fly physics
		// cannot report a grounded landing to release the held pose.
		ClearJumpEdgeJK3( );
		return false;
	}
	if ( backup && gameLocal.time >= backup ) {
		// NPC_JumpBackingUp retries the pending destination without another
		// random cooldown or a second choice of an outgoing edge.
		StopMove( MOVE_STATUS_DONE );
		idEntityPtr<idEntity> target;
		const int			  targetId = spawnArgs.GetInt( "waypointJumpTarget" );
		const bool			  launched =
			( !targetId || ( target.SetSpawnId( targetId ) && target.GetEntity( ) ) ) &&
			TryJumpEdgeJK3( destination, target.GetEntity( ), spawnArgs.GetBool( "waypointJumpHilt" ) );
		if ( !launched ) {
			ClearJumpEdgeJK3( );
		}
		return launched;
	}
	if ( !backup && gameLocal.time > spawnArgs.GetInt( "waypointJumpTime" ) &&
		 jkx::JumpLandedSP( physicsObj.OnGround( ), InJumpPadFlight( ) ) ) {
		ClearJumpEdgeJK3( );
		return false;
	}
	TurnToward( destination );
	return true;
}

// NPC_Jump traces the whole hull in quarter-second chords. A near
// landing on walkable ground is a success, but the jump target itself
// and do-not-enter volumes are never landing surfaces.
static bool ClearJumpArcJK3( jkxNPC &actor, const idVec3 &goal, const idVec3 &velocity, float travel,
							 idEntity *target ) {
	const idPhysics &body	  = *actor.GetPhysics( );
	const idVec3	 start	  = body.GetOrigin( );
	const int		 mask	  = body.GetClipMask( ) | CONTENTS_AAS_SOLID;
	idVec3			 previous = start;
	const int		 duration = Max( 1, int( travel * 1000 ) );
	trace_t			 trace;
	for ( int elapsed = 0; elapsed < duration; ) {
		elapsed			  = Min( duration, elapsed + 250 );
		const float	 t	  = MS2SEC( elapsed );
		const idVec3 next = start + velocity * t + body.GetGravity( ) * ( 0.5f * t * t );
		if ( gameLocal.TraceBounds( &actor, trace, previous, next, body.GetBounds( ), mask, &actor ) ) {
			return trace.fraction > 0 && !( trace.c.contents & CONTENTS_AAS_SOLID ) &&
				   ( !target || gameLocal.GetTraceEntity( trace ) != target ) && trace.c.normal.z > 0.7f &&
				   ( trace.endpos - goal ).LengthSqr( ) < Square( 64.0f );
		}
		previous = next;
	}
	return gameLocal.TraceBounds( &actor, trace, previous, previous - idVec3( 0, 0, 128 ), body.GetBounds( ),
								  body.GetClipMask( ), &actor ) &&
		   ( !target || gameLocal.GetTraceEntity( trace ) != target );
}

bool jkxNPC::TryJumpEdgeJK3( const idVec3 &destinationFeet, idEntity *target, bool targetHilt ) {
	const int		   now	  = gameLocal.time;
	const int		   backup = spawnArgs.GetInt( "waypointJumpBackup" );
	const idAnimBlend &legs	  = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *clip	  = legs.AnimFullName( );
	const bool		   rolling =
		legs.GetEndTime( ) > now && ( !idStr::Icmp( clip, "BOTH_ROLL_F" ) || !idStr::Icmp( clip, "BOTH_ROLL_B" ) ||
									  !idStr::Icmp( clip, "BOTH_ROLL_L" ) || !idStr::Icmp( clip, "BOTH_ROLL_R" ) );
	if ( !CanJumpEdgeJK3( ) || aifl.dead || spawnArgs.GetBool( "no_acrobatics" ) || !physicsObj.OnGround( ) ||
		 InJumpPadFlight( ) || move.fl.noGravity || move.moveType == MOVETYPE_FLY || physicsObj.GetGravity( ).z >= 0 ||
		 jk2::InKnockdown( legs, now ) || rolling || spawnArgs.FindKey( "waypointJumpTime" ) || now < backup ||
		 now < spawnArgs.GetInt( "jumpBackupTime" ) || ( !backup && now < spawnArgs.GetInt( "jumpNextCheckTime" ) ) ) {
		return false;
	}
	const bool entity = target || targetHilt;
	if ( !backup ) {
		spawnArgs.SetInt( "jumpNextCheckTime", now + DecisionDelay( 1000, jkx::JumpCheckMaxJK3( entity ) ) );
		if ( target && target->IsType( idActor::Type ) && !target->GetPhysics( )->HasGroundContacts( ) ) {
			return false;
		}
	}

	// NPC_TryJump(position) tests support three origin-to-floor lengths
	// below the point. In Q4 the actor origin is already at its feet.
	const idVec3 start = physicsObj.GetOrigin( );
	const idVec3 raised( 0, 0, 24 );
	const int	 mask = physicsObj.GetClipMask( );
	trace_t		 trace;
	if ( !backup && !entity ) {
		gameLocal.TracePoint( this, trace, destinationFeet + raised, destinationFeet - raised * 2, mask, this );
		if ( trace.fraction >= 1.0f ) {
			return false;
		}
	}
	const char *kind	   = spawnArgs.GetString( "npc_class" );
	const bool	rocket	   = !idStr::Icmp( kind, "rockettrooper" );
	idVec3		direction  = destinationFeet - start;
	const float rise	   = direction.z;
	direction.z			   = 0;
	const float horizontal = direction.Normalize( );
	if ( !jkx::JumpInRangeJK3( horizontal, rise, entity, rocket ) ) {
		return false;
	}
	// The wall check precedes the short jump rejection. STEER::Flee
	// requests maximum speed for one second. AAS must accept the retreat.
	if ( !backup && horizontal > 0 && jkx::TimerDone( spawnArgs, "jumpBackupDebounce", now ) ) {
		gameLocal.TracePoint( this, trace, start + raised, start + raised + direction * 34, mask, this );
		if ( trace.fraction < 1 ) {
			const float speed = spawnArgs.GetFloat( "script_run_speed", spawnArgs.GetString( "runSpeed", "300" ) );
			if ( speed <= 0 || !MoveTo( start - direction * speed, 1.0f ) ) {
				return false;
			}
			spawnArgs.SetVector( "waypointJumpDest", destinationFeet );
			spawnArgs.SetInt( "waypointJumpBackup", now + 1000 );
			spawnArgs.SetInt( "waypointJumpTarget", target ? gameLocal.GetSpawnId( target ) : 0 );
			spawnArgs.SetBool( "waypointJumpHilt", targetHilt );
			spawnArgs.SetInt( "jumpBackupDebounce", now + 5000 );
			TurnToward( destinationFeet );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_WAYPOINT_BACKUP actor=%s until=%d\n", GetName( ), now + 1000 );
			}
			return true;
		}
	}
	if ( !jkx::ForceJumpRangeJK3( horizontal, rise ) ) {
		return false;
	}
	idVec3 goal = destinationFeet;
	if ( entity ) {
		// Target jumps try eight positions in order, not a random side.
		// A detached hilt has a three-unit radius in WP_SaberLaunch.
		const float radius =
			1.5f * ( physicsObj.GetBounds( )[ 1 ].x + ( target ? target->GetPhysics( )->GetBounds( )[ 1 ].x : 3.0f ) );
		if ( !target || ( target->GetPhysics( )->GetOrigin( ) - goal ).LengthSqr( ) < Square( radius ) ) {
			int side = spawnArgs.GetInt( "jumpSide" );
			for ( int attempt = 0; attempt < 8; ++attempt ) {
				side			   = jkx::JumpSideJK3( side );
				const idVec3 probe = destinationFeet + idVec3( jkx::JumpOffsetXJK3( side ) * radius,
															   jkx::JumpOffsetYJK3( side ) * radius, 0 );
				gameLocal.TraceBounds( this, trace, probe + idVec3( 0, 0, CM_CLIP_EPSILON ), probe - idVec3( 0, 0, 56 ),
									   physicsObj.GetBounds( ), mask | CONTENTS_AAS_SOLID, this );
				if ( trace.fraction > 0 && trace.fraction < 1 &&
					 ( !target || gameLocal.GetTraceEntity( trace ) != target ) ) {
					goal = probe;
					break;
				}
			}
			spawnArgs.SetInt( "jumpSide", side );
		}
	}
	const idVec3 delta	  = goal - start;
	const float	 distance = delta.Length( );
	if ( distance < 1 ) {
		return false;
	}
	// NPC_Jump limits the speed before compensating for gravity and tries
	// alternating arcs. Do not clamp the gravity-compensated velocity.
	const float gravity = physicsObj.GetGravity( ).z;
	jkx::jumpArcJK3_t arc( distance );
	for ( int attempt = 1; attempt <= 10; ++attempt ) {
		const float travel	 = distance / arc.speed;
		idVec3		velocity = delta / travel;
		velocity.z -= 0.5f * gravity * travel;
		if ( ClearJumpArcJK3( *this, goal, velocity, travel, target ) ) {
			const bool			  jet	 = rocket || !idStr::Icmp( kind, "bobafett" );
			const bool			  howler = IsType( jkxHowler::Type );
			const jk2::jediRank_t rank =
				IsType( jkxJedi::Type ) ? static_cast<jkxJedi *>( this )->Rank( ) : jk2::RANK_CIVILIAN;
			const bool force =
				jet ||
				( !idStr::Icmp( kind, "reborn" ) && idStr::Icmp( spawnArgs.GetString( "npc_weapon" ), "wp_saber" ) ) ||
				( rank != jk2::RANK_CREWMAN && rank <= jk2::RANK_LT_JG );
			const char *pose = howler ? "jump" : force ? "BOTH_FORCEJUMP1" : "BOTH_FLIP_F";
			if ( !force && !howler && !idStr::Icmp( kind, "alora" ) && DecisionDelay( 0, 3 ) ) {
				static const char *const flips[] = { "BOTH_ALORA_FLIP_1", "BOTH_ALORA_FLIP_2", "BOTH_ALORA_FLIP_3" };
				pose							 = flips[ DecisionDelay( 0, 2 ) ];
			}
			const int anim = animator.GetAnim( pose );
			if ( !anim ) {
				return false;
			}
			StopMove( MOVE_STATUS_DONE );
			TurnToward( goal );
			if ( howler ) {
				animator.PlayAnim( ANIMCHANNEL_ALL, anim, now, 0 );
			} else {
				JumpClip( pose, true );
				if ( jet ) {
					// NPC_JumpSound actually requests flight. A recharging
					// jet does not prevent the ballistic jump itself.
					if ( IsType( jkxStormtrooper::Type ) ) {
						static_cast<jkxStormtrooper *>( this )->FlyStartJK3( 0 );
					}
				} else {
					jkx::PlayForceCue( *this, "snd_jump" );
				}
			}
			spawnArgs.Delete( "waypointJumpBackup" );
			spawnArgs.SetVector( "waypointJumpDest", goal );
			spawnArgs.SetInt( "waypointJumpTime", now );
			if ( IsType( jkxJedi::Type ) ) {
				spawnArgs.SetFloat( "jumpStartHeight", start.z );
				spawnArgs.SetBool( "duelJumping", true );
				spawnArgs.SetInt( "navWeaponUntil", animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) );
			}
			spawnArgs.SetInt( "duck", 0 );
			physicsObj.SetLinearVelocity( velocity );
			if ( DebugActions( ) ) {
				if ( jet ) {
					gameLocal.Printf( "JK3_JUMP actor=%s t=%d goal=%s speed=%.1f\n", GetName( ), now, goal.ToString( ),
									  velocity.Length( ) );
				}
				gameLocal.Printf( "JK3_WAYPOINT_JUMP actor=%s goal=(%s) velocity=(%s) pose=%s\n", GetName( ),
								  goal.ToString( ), velocity.ToString( ), pose );
			}
			return true;
		}
		if ( !arc.Next( attempt ) ) {
			break;
		}
	}
	return false;
}
