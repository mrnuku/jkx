// Included inside jkx by the shared campaign jump owner. Raven Academy bg_pmove.cpp.
static void LaunchJK3( idPlayer &player, idPhysics_Player &physics, const char *clip, const idVec3 &velocity,
					   int cost ) {
	if ( !player.GetAnimator( )->GetAnim( clip ) ) {
		return;
	}
	idDict &args = player.spawnArgs;
	SetJumpPose( player, clip );
	physics.SetLinearVelocity( velocity );
	args.SetBool( "slowMoFall", true );
	args.Delete( "jump_extend" );
	if ( cost ) {
		args.SetInt( "forcePower", Max( 0, args.GetInt( "forcePower", "100" ) - cost ) );
		args.SetInt( "force_regen_at", gameLocal.time + JK2_FORCE_RECOVERY_DELAY );
		jkx::PlayForceCue( player, "snd_jump" );
	}
}

static void AdjustAngleForWallRunUp( idPlayer &player, idPhysics_Player &physics, const idBounds &hull,
									 const idVec3 &from, const idVec3 &forward, int remaining, bool pressed ) {
	const trace_t wall = JumpTrace( player, hull, from, forward * 128, MASK_PLAYERSOLID );
	const int	  length =
		player.GetAnimator( )->AnimLength( player.GetAnimator( )->GetAnim( "BOTH_FORCEWALLRUNFLIP_START" ) );
	if ( pressed && remaining < length - 250 && wall.fraction < 0.125f ) {
		idVec3 push = physics.GetLinearVelocity( );
		push.x *= 0.5f;
		push.y *= 0.5f;
		push.z += 200;
		LaunchJK3( player, physics, "BOTH_FORCEWALLRUNFLIP_END", push - forward * 150, 0 );
		return;
	}
	if ( wall.fraction > 0.5f ) {
		const idVec3  top	= wall.endpos + idVec3( 0, 0, 28 );
		const trace_t ledge = JumpTrace( player, physics.GetBounds( ), top, idVec3( 0, 0, -64 ), MASK_PLAYERSOLID );
		if ( ledge.fraction > 0 && ledge.fraction < 1 && ledge.c.normal.z > 0.7f ) {
			LaunchJK3( player, physics, "BOTH_FORCEWALLRUNFLIP_ALT", forward * 100 + idVec3( 0, 0, 200 ), 0 );
			return;
		}
	}
	if ( remaining > 0 && player.usercmd.forwardmove > 0 && wall.fraction < 1 && WallRunSurfaceJK3( wall.c.normal.z ) &&
		 JumpTrace( player, hull, from, idVec3( 0, 0, 64 ), MASK_PLAYERSOLID ).fraction >= 1 ) {
		idAngles facing = player.viewAngles;
		facing.yaw		= wall.c.normal.ToYaw( ) + 180;
		player.SetViewAngles( facing );
		idVec3 velocity = -wall.c.normal * 128;
		if ( remaining > 200 ) {
			velocity.z = 250;
		}
		physics.SetLinearVelocity( velocity );
		return;
	}
	LaunchJK3( player, physics, "BOTH_FORCEWALLRUNFLIP_END", forward * -150 + idVec3( 0, 0, 200 ), 0 );
}

static bool CheckJumpJK3( idPlayer &player, idPhysics_Player &physics, const usercmd_t &input, const idAngles &angles,
						  int rank, bool takeoff, bool pressed, const idVec3 &from, const movementState_t &state,
						  const idVec3 &incoming ) {
	idDict		&args	   = player.spawnArgs;
	const idVec3 forward   = idAngles( 0, angles.yaw, 0 ).ToForward( );
	const int	 remaining = state.poseEnd - gameLocal.time;
	const idStr	 pose	   = args.GetString( "jump_pose" );
	if ( !takeoff && pose.Find( "BOTH_FORCELONGLEAP_" ) == 0 ) {
		if ( remaining > 0 ) {
			idVec3 velocity = forward * 475.0f;
			velocity.z		= remaining > 150 ? Max( incoming.z, 0.0f ) : incoming.z;
			physics.SetLinearVelocity( velocity );
		}
		return true;
	}
	const int energy = args.GetInt( "forcePower", "100" );
	if ( takeoff && pressed && args.GetInt( "force_speed_until" ) > gameLocal.time &&
		 CanLongLeapJK3( rank, energy, gameLocal.time - args.GetInt( "force_speed_started", "-1000" ),
						 input.forwardmove, input.rightmove ) ) {
		LaunchJK3( player, physics, "BOTH_FORCELONGLEAP_START", forward * 475 + idVec3( 0, 0, 320 ), 20 );
		args.Delete( "force_speed_until" );
		args.Delete( "force_speed_started" );
		return true;
	}
	idBounds hull = physics.GetBounds( );
	hull[ 0 ].z	  = 24;
	hull[ 1 ].z	  = 48;
	if ( !takeoff && pose == "BOTH_FORCEWALLRUNFLIP_START" ) {
		AdjustAngleForWallRunUp( player, physics, hull, from, forward, remaining, pressed );
		return true;
	}
	if ( !JumpCameraAllowsFlip( player ) || args.GetBool( "lock_player_weapons" ) ||
		 physics.GetWaterLevel( ) >= WATERLEVEL_WAIST ) {
		return true;
	}
	if ( takeoff && input.rightmove ) {
		return ( input.buttons & BUTTON_ATTACK ) ||
			   args.GetBool( input.forwardmove ? "no_wall_runs" : "no_wall_flips" );
	}
	if ( takeoff && pressed && input.forwardmove > 0 && rank > 1 && energy >= 10 && incoming.LengthSqr( ) > 40000 ) {
		const bool run = rank >= 3;
		if ( args.GetBool( run ? "no_wall_runs" : "no_wall_flips" ) ) {
			return true;
		}
		const trace_t wall = JumpTrace( player, hull, from, forward * 32, CONTENTS_SOLID );
		if ( wall.fraction >= 1 || wall.c.normal * -forward <= 0.7f ) {
			return true;
		}
		if ( run ) {
			idVec3 velocity = physics.GetLinearVelocity( );
			velocity.z		= JK2_JUMP_STRENGTHS[ 2 ] / 2;
			LaunchJK3( player, physics, "BOTH_FORCEWALLRUNFLIP_START", velocity, 10 );
		} else {
			const trace_t high = JumpTrace( player, hull, from + idVec3( 0, 0, 64 ), forward * 32, CONTENTS_SOLID );
			const trace_t back = JumpTrace( player, hull, from, -forward * 128, CONTENTS_SOLID );
			if ( high.fraction > 0 && high.fraction < 1 &&
				 JumpTrace( player, hull, back.endpos, idVec3( 0, 0, -384 ), CONTENTS_SOLID ).fraction < 1 ) {
				LaunchJK3( player, physics, "BOTH_WALL_FLIP_BACK1",
						   -forward * 150 + idVec3( 0, 0, JK2_JUMP_STRENGTHS[ 2 ] / 2.25f ), 10 );
			}
		}
		return true;
	}
	// The midair forward tap branch in Outcast is commented out in Academy.
	return !takeoff && pose != "BOTH_WALL_RUN_LEFT" && pose != "BOTH_WALL_RUN_RIGHT";
}
