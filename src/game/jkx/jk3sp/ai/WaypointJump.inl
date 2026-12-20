// NPC_spawn supplies SCF_NAV_CAN_JUMP independently of the current
// animation, retry window and floor contact checked by NPC_CanTryJump.
bool jkxNPC::CanJumpEdgeJK3( ) const {
	const char *kind = spawnArgs.GetString( "npc_class" );
	return AcademyBehavior( ) &&
		   ( spawnArgs.GetBool( "nav_can_jump" ) || spawnArgs.GetInt( "force_jump_level" ) > 0 ||
			 IsType( jkxHowler::Type ) || !idStr::Icmp( kind, "bobafett" ) || !idStr::Icmp( kind, "rockettrooper" ) );
}

void jkxNPC::ClearJumpEdgeJK3( ) {
	if ( spawnArgs.FindKey( "waypointJumpBackup" ) ) {
		StopMove( MOVE_STATUS_DONE );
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
	if ( backup && gameLocal.time >= backup ) {
		// NPC_JumpBackingUp retries the pending destination without another
		// random cooldown or a second choice of an outgoing edge.
		StopMove( MOVE_STATUS_DONE );
		const bool launched = TryJumpEdgeJK3( destination );
		if ( !launched ) {
			ClearJumpEdgeJK3( );
		}
		return launched;
	}
	if ( !backup && gameLocal.time > spawnArgs.GetInt( "waypointJumpTime" ) && physicsObj.OnGround( ) &&
		 !InJumpPadFlight( ) ) {
		ClearJumpEdgeJK3( );
		return false;
	}
	TurnToward( destination );
	return true;
}

bool jkxNPC::TryJumpEdgeJK3( const idVec3 &destinationFeet ) {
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
	if ( !backup ) {
		spawnArgs.SetInt( "jumpNextCheckTime", now + DecisionDelay( 1000, 2000 ) );
	}

	// NPC_TryJump(position) tests support three origin-to-floor lengths
	// below the point. In Q4 the actor origin is already at its feet.
	const idVec3 start = physicsObj.GetOrigin( );
	const idVec3 raised( 0, 0, 24 );
	const int	 mask = physicsObj.GetClipMask( );
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, destinationFeet + raised, destinationFeet - raised * 2, mask, this );
	if ( trace.fraction >= 1.0f ) {
		return false;
	}
	const char *kind	   = spawnArgs.GetString( "npc_class" );
	const bool	rocket	   = !idStr::Icmp( kind, "rockettrooper" );
	idVec3		direction  = destinationFeet - start;
	const float rise	   = direction.z;
	direction.z			   = 0;
	const float horizontal = direction.Normalize( );
	if ( horizontal > ( rocket ? 1200 : 750 ) || rise < ( rocket ? -1000 : -450 ) ) {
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
			spawnArgs.SetInt( "jumpBackupDebounce", now + 5000 );
			TurnToward( destinationFeet );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_WAYPOINT_BACKUP actor=%s until=%d\n", GetName( ), now + 1000 );
			}
			return true;
		}
	}
	if ( rise == 0 && horizontal <= 128 ) {
		return false;
	}
	// A point trace is not enough for the final landing. Keep the native
	// hull clear of other actors and reject slopes without walkable support.
	gameLocal.TraceBounds( this, trace, destinationFeet + raised, destinationFeet - idVec3( 0, 0, 128 ),
						   physicsObj.GetBounds( ), mask, this );
	const idEntity *support = gameLocal.GetTraceEntity( trace );
	if ( trace.fraction <= 0 || trace.fraction >= 1 || trace.c.normal.z < 0.7f ||
		 ( support && support->IsType( idActor::Type ) ) ) {
		return false;
	}
	const idVec3 goal	  = trace.endpos + idVec3( 0, 0, CM_CLIP_EPSILON );
	const idVec3 delta	  = goal - start;
	const float	 distance = delta.Length( );
	if ( distance < 1 ) {
		return false;
	}
	// NPC_Jump limits the speed before compensating for gravity and tries
	// alternating arcs. TestTrajectory sweeps the same Q4 actor clip model.
	const float gravity = physicsObj.GetGravity( ).z;
	const float initial = idMath::ClampFloat( 30, 500, distance );
	float		speed	= initial;
	int			below	= 0;
	int			above	= 0;
	bool		low		= false;
	bool		high	= false;
	for ( int attempt = 1; attempt <= 10; ++attempt ) {
		const float travel	 = distance / speed;
		idVec3		velocity = delta / travel;
		velocity.z -= 0.5f * gravity * travel;
		if ( velocity.z > 0 && velocity.z + gravity * travel <= 0 &&
			 TestTrajectory( start, goal, velocity.z, gravity, travel, FLT_MAX, physicsObj.GetClipModel( ), mask, this,
							 NULL, 0 ) ) {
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
			TurnToward( destinationFeet );
			if ( howler ) {
				animator.PlayAnim( ANIMCHANNEL_ALL, anim, now, 0 );
			} else {
				JumpClip( pose, true );
				if ( jet ) {
					StartSound( "snd_takeoff", SND_CHANNEL_ITEM, 0, false, NULL );
				} else {
					jkx::PlayForceCue( *this, "snd_jump" );
				}
			}
			spawnArgs.Delete( "waypointJumpBackup" );
			spawnArgs.SetVector( "waypointJumpDest", destinationFeet );
			spawnArgs.SetInt( "waypointJumpTime", now );
			spawnArgs.SetInt( "duck", 0 );
			physicsObj.SetLinearVelocity( velocity );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_WAYPOINT_JUMP actor=%s goal=(%s) velocity=(%s) pose=%s\n", GetName( ),
								  goal.ToString( ), velocity.ToString( ), pose );
			}
			return true;
		}
		if ( ( attempt & 1 ) && !low ) {
			speed = initial - 50 * ++below;
		} else if ( !high ) {
			speed = initial + 50 * ++above;
		} else {
			break;
		}
		if ( speed > 500 ) {
			speed = 500;
			high  = true;
		} else if ( speed < 30 ) {
			speed = 30;
			low	  = true;
		}
	}
	return false;
}
