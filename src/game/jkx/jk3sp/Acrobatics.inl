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
	return false;
}
