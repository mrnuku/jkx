// Raven PM_TryRoll. Only the player's selected live enemy bypasses the path preflight.
// Actual movement always collides through idPhysics_Player.
static bool CanRollTo( idPlayer &player, idPhysics_Player &physics, const idAngles &angles, int direction,
					   bool academy ) {
	const idActor *enemy = jkx::PlayerLookEnemy( player );
	if ( enemy && enemy->health > 0 ) {
		return true;
	}
	const idMat3 axis		  = idAngles( 0.0f, angles.yaw, 0.0f ).ToMat3( );
	const idVec3 directions[] = { axis[ 0 ], -axis[ 0 ], axis[ 1 ], -axis[ 1 ] };
	const idVec3 origin		  = physics.GetOrigin( );
	const idVec3 end		  = origin + directions[ direction ] * 192.0f;
	idBounds	 hull		  = physics.GetBounds( );
	hull[ 0 ].z += 18.0f;
	hull[ 1 ].z = hull[ 0 ].z - 18.0f + idPlayer::MovementHullHeight( true );
	trace_t trace;
	gameLocal.TraceBounds( &player, trace, origin, end, hull, CONTENTS_SOLID | CONTENTS_PLAYERCLIP, &player );
	const bool blocked = trace.fraction < 1.0f;
	idEntity  *hit	   = blocked ? gameLocal.entities[ trace.c.entityNum ] : NULL;
	if ( !blocked ) {
		gameLocal.TraceBounds( &player, trace, end, end + physics.GetGravityNormal( ) * 256.0f, hull, CONTENTS_SOLID,
							   &player );
	}
	const bool floor = !blocked && trace.fraction < 1.0f;
	const bool door	 = hit && hit->IsType( idDoor::Type );
	return jkx::RollPathClear( blocked, door && jkx::EntIsUnlockedDoor( *static_cast<idDoor *>( hit ), academy ),
							   !door && hit && hit->spawnArgs.GetBool( "breakable_glass" ), floor );
}

static bool RunningForRoll( const char *legs, bool academy ) {
	static const char *const common[] = {
		"BOTH_RUN1",		   "BOTH_RUN2",		"BOTH_RUNBACK1",		"BOTH_RUNBACK2",
		"BOTH_RUN1START",	   "BOTH_RUN1STOP", "BOTH_RUNSTRAFE_LEFT1", "BOTH_RUNSTRAFE_RIGHT1",
		"BOTH_FORCEHEAL_START" };
	for ( const char *clip : common ) {
		if ( !idStr::Icmp( legs, clip ) ) {
			return true;
		}
	}
	if ( academy ) {
		return !idStr::Icmp( legs, "BOTH_RUN4" ) || !idStr::Icmp( legs, "BOTH_RUN_STAFF" ) ||
			   !idStr::Icmp( legs, "BOTH_RUN_DUAL" ) || !idStr::Icmp( legs, "BOTH_RUNBACK_STAFF" );
	}
	return !idStr::Icmp( legs, "BOTH_WALKTORUN1" ) || !idStr::Icmp( legs, "BOTH_RUNINJURED1" ) ||
		   !idStr::Icmp( legs, "BOTH_RUNAWAY1" );
}

static bool TryRoll( idPlayer &player, idPhysics_Player &physics, idAnimator &animator, const usercmd_t &input,
					 const idAngles &angles, idDict &args, bool academy ) {
	if ( input.forwardmove == 0 && input.rightmove == 0 ) {
		return false;
	}
	jkx::saberMoveName_t move = jkx::LS_READY;
	if ( player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
		move = static_cast<jkxWeaponSaber *>( player.weapon )->HeldMoves( ).Current( );
	}
	const char *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimName( );
	const char *legs  = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimName( );
	if ( academy && move >= jkx::LS_JUMPATTACK_CART_LEFT && move <= jkx::LS_LEAP_ATTACK ) {
		return false;
	}
	if ( !jkx::PlayerCanRoll( move, jkx::SaberInSpecialAttack( torso ), jkx::SpinningSaberAnim( legs ),
							  jkx::JumpCameraAllowsFlip( player ) ) ) {
		return false;
	}
	const int direction = JK2MoveDirection( input );
	const int length	= animator.AnimLength( animator.GetAnim( jk2RollClips[ direction ] ) );
	if ( length <= 0 || !CanRollTo( player, physics, angles, direction, academy ) ) {
		return false;
	}
	args.SetInt( "roll_direction", direction );
	args.SetInt( "roll_until", gameLocal.time + length );
	return true;
}
