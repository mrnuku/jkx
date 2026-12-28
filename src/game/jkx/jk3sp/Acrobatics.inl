// Copyright (C) 2026 JKX
// Included inside jkx by the shared campaign jump owner. Raven Academy bg_pmove.cpp.
static bool LaunchJK3( idPlayer &player, idPhysics_Player &physics, const char *clip, const idVec3 &velocity,
					   int cost ) {
	if ( !player.GetAnimator( )->GetAnim( clip ) || !SetJumpPose( player, clip ) ) {
		return false;
	}
	idDict &args = player.spawnArgs;
	physics.SetLinearVelocity( velocity );
	args.SetBool( "slowMoFall", true );
	args.Delete( "jump_extend" );
	if ( cost ) {
		SpendForcePower( args, LevitationBalance( args.GetInt( "forcePower", "100" ), cost ) );
		jkx::PlayForceCue( player, "snd_jump" );
	}
	return true;
}

static void AdjustAngleForWallRunUp( idPlayer &player, idPhysics_Player &physics, const idBounds &hull,
									 const idVec3 &from, const idVec3 &forward, int remaining, bool pressed ) {
	const trace_t wall = JumpTrace( player, hull, from, forward * 128, MASK_PLAYERSOLID );
	const idAnimator &animator = *player.GetAnimator( );
	const int		  length   = NominalAnimLength( animator, animator.GetAnim( "BOTH_FORCEWALLRUNFLIP_START" ) );
	if ( pressed && remaining < length - 250 && wall.fraction < 0.125f ) {
		idVec3 push = physics.GetLinearVelocity( );
		push.x *= 0.5f;
		push.y *= 0.5f;
		push.z += 200;
		LaunchJK3( player, physics, "BOTH_FORCEWALLRUNFLIP_END", push - forward * 150, 0 );
		return;
	}
	// Raven PM_AdjustAngleForWallRunUp treats lost wall contact as a possible crest.
	// Use the alternate flip only if the probe finds a floor the player can stand on.
	if ( wall.fraction > 0.5f ) {
		const idVec3  top	= wall.endpos + idVec3( 0, 0, 28 );
		const trace_t ledge = JumpTrace( player, physics.GetBounds( ), top, idVec3( 0, 0, -64 ), MASK_PLAYERSOLID );
		if ( ledge.fraction < 1 && CrestJK3( wall.fraction, ledge.fraction, ledge.c.normal.z ) ) {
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

// PM_GrabWallForJump and PM_AdjustAngleForWallJump. Only debug melee extends the hold indefinitely.
static bool AdjustAngleForWallJump( idPlayer &player, idPhysics_Player &physics, const idBounds &hull,
									const idVec3 &from, const idAngles &angles, int direction, bool attached,
									int remaining ) {
	const idMat3	  yaw		   = idAngles( 0, angles.yaw, 0 ).ToMat3( );
	const idVec3	  directions[] = { yaw[ 0 ], -yaw[ 0 ], yaw[ 1 ], -yaw[ 1 ] };
	const int		  yawAdjust[]  = { 180, 0, 90, -90 };
	const char *const names[]	   = { "FORWARD", "BACK", "LEFT", "RIGHT" };
	const idVec3	  check		   = directions[ direction ];
	const trace_t	  wall =
		JumpTrace( player, hull, from, check * ( attached ? 128 : 16 ), attached ? MASK_PLAYERSOLID : CONTENTS_SOLID );
	idDict			 &args		   = player.spawnArgs;
	if ( !attached ) {
		if ( wall.fraction >= 1 || !GrabWallJK3( wall.c.normal.z, wall.c.normal * -check, false,
												 physics.GetLinearVelocity( ) * wall.c.normal ) ) {
			return false;
		}
		const idStr clip = idStr( "BOTH_FORCEWALLREBOUND_" ) + names[ direction ];
		if ( !player.GetAnimator( )->GetAnim( clip ) || !SetJumpPose( player, clip ) ) {
			return false;
		}
		args.SetInt( "wall_direction", direction );
		args.Delete( "jump_extend" );
		args.SetBool( "jump_legs_only", false );
	} else if ( wall.fraction >= 1 || !HoldWallJK3( remaining, wall.fraction, wall.c.normal.z ) ) {
		args.Delete( "wall_direction" );
		physics.SetLinearVelocity( check * -200 + idVec3( 0, 0, 336 ) );
		physics.SetKnockBack( 500, true );
		SpendForcePower( args, LevitationBalance( args.GetInt( "forcePower", "100" ) ) );
		jkx::PlayForceCue( player, "snd_jump" );
		return true;
	}
	idAngles facing = angles;
	facing.yaw		= wall.c.normal.ToYaw( ) + yawAdjust[ direction ];
	player.SetViewAngles( facing );
	physics.SetLinearVelocity( -wall.c.normal * 128 );
	return true;
}

static bool CheckJumpJK3( idPlayer &player, idPhysics_Player &physics, const usercmd_t &input, const idAngles &angles,
						  int rank, bool takeoff, bool pressed, const idVec3 &from, const movementState_t &state,
						  const idVec3 &incoming ) {
	idDict		&args	   = player.spawnArgs;
	const idVec3 forward   = idAngles( 0, angles.yaw, 0 ).ToForward( );
	const int	 remaining = state.poseEnd - gameLocal.time;
	const idStr	 pose	   = args.GetString( "jump_pose" );
	idBounds	 probe	   = physics.GetBounds( );
	probe[ 0 ].z		   = 24;
	probe[ 1 ].z		   = 48;
	if ( !takeoff && args.FindKey( "wall_direction" ) ) {
		return AdjustAngleForWallJump( player, physics, probe, from, angles,
									   JK2MoveDirectionIndex( args, "wall_direction" ), true, remaining );
	}
	if ( !takeoff && pose.Find( "BOTH_FORCELONGLEAP_" ) == 0 ) {
		const trace_t impact = JumpTrace( player, probe, from, forward * 16, CONTENTS_SOLID );
		if ( impact.fraction < 1 && impact.c.normal.z == 0 &&
			 !jkxWeaponSaber::RestrictsMovement( player, "no_wall_grab" ) &&
			 incoming * impact.c.normal <= -0.65f * incoming.Length( ) ) {
			return AdjustAngleForWallJump( player, physics, probe, from, angles, JK2_MOVE_FORWARD, false, remaining );
		}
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
		if ( LaunchJK3( player, physics, "BOTH_FORCELONGLEAP_START", forward * 475 + idVec3( 0, 0, 320 ), 20 ) ) {
			RecordPower( player, "jump", true );
			args.Delete( "force_speed_until" );
			args.Delete( "force_speed_started" );
			// PM_CheckJump requests the shot even at low d_slowmodeath.
			// The shared gate still rejects an active time-scale override.
			player.StartMatrixEffectSP( args.GetInt( "jump_pose_end" ) - gameLocal.time + 500 );
		}
		return true;
	}
	const idBounds &hull = probe;
	if ( !takeoff && pose == "BOTH_FORCEWALLRUNFLIP_START" ) {
		AdjustAngleForWallRunUp( player, physics, hull, from, forward, remaining, pressed );
		return true;
	}
	if ( !JumpCameraAllowsFlip( player ) || args.GetBool( "lock_player_weapons" ) ||
		 physics.GetWaterLevel( ) >= WATERLEVEL_WAIST || args.GetInt( "force_rage_recovery" ) >= gameLocal.time ) {
		return true;
	}
	if ( takeoff && input.rightmove ) {
		// PM_CheckJump gives a lateral saber attack priority over a wall move.
		const bool saberAttack =
			player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) && ( input.buttons & BUTTON_ATTACK );
		return TryingCartwheelJK3( rank, input.rightmove, saberAttack, true, input.upmove, false, 0 ) ||
			   jkxWeaponSaber::RestrictsMovement( player, input.forwardmove ? "no_wall_runs" : "no_wall_flips" );
	}
	if ( takeoff && pressed && input.forwardmove > 0 && rank > 1 && incoming.LengthSqr( ) > 40000 ) {
		const bool run = rank >= 3;
		if ( jkxWeaponSaber::RestrictsMovement( player, run ? "no_wall_runs" : "no_wall_flips" ) ) {
			return true;
		}
		const trace_t wall = JumpTrace( player, hull, from, forward * 32, CONTENTS_SOLID );
		if ( wall.fraction >= 1 || wall.c.normal * -forward <= 0.7f ) {
			return true;
		}
		if ( run ) {
			idVec3 velocity = physics.GetLinearVelocity( );
			velocity.z		= forceJumpStrengths[ 2 ] / 2;
			LaunchJK3( player, physics, "BOTH_FORCEWALLRUNFLIP_START", velocity, 10 );
		} else {
			const trace_t high = JumpTrace( player, hull, from + idVec3( 0, 0, 64 ), forward * 32, CONTENTS_SOLID );
			const trace_t back = JumpTrace( player, hull, from, -forward * 128, CONTENTS_SOLID );
			if ( high.fraction > 0 && high.fraction < 1 &&
				 JumpTrace( player, hull, back.endpos, idVec3( 0, 0, -384 ), CONTENTS_SOLID ).fraction < 1 ) {
				LaunchJK3( player, physics, "BOTH_WALL_FLIP_BACK1",
						   -forward * 150 + idVec3( 0, 0, forceJumpStrengths[ 2 ] / 2.25f ), 10 );
			}
		}
		return true;
	}
	const idAnimBlend &legs = *player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *clip = legs.AnimFullName( );
	if ( !takeoff && pressed && ( input.forwardmove || input.rightmove ) &&
		 !jkxWeaponSaber::RestrictsMovement( player, "no_wall_grab" ) &&
		 CanReboundJK3( rank, energy, gameLocal.time - state.lastGround,
						args.FindKey( "jump_start_height" ) ? from.z - args.GetFloat( "jump_start_height" ) : 0.0f,
						incoming.z, cvarSystem->GetCVarBool( "g_debugMelee" ) ) &&
		 ReboundPoseJK3( clip, legs.GetEndTime( ) - gameLocal.time, InSpecialJump( clip ) ) ) {
		const int direction = input.rightmove ? ( input.rightmove > 0 ? JK2_MOVE_RIGHT : JK2_MOVE_LEFT )
											  : ( input.forwardmove > 0 ? JK2_MOVE_FORWARD : JK2_MOVE_BACKWARD );
		if ( AdjustAngleForWallJump( player, physics, probe, from, angles, direction, false, remaining ) ) {
			return true;
		}
	}
	// The midair forward tap branch in Outcast is commented out in Academy.
	return !takeoff && pose != "BOTH_WALL_RUN_LEFT" && pose != "BOTH_WALL_RUN_RIGHT";
}
