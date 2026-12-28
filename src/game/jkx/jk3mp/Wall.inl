// Copyright (C) 2026 JKX
// Included after the MP waist-height WallTrace. These decisions use
// predicted jump identity and command time rather than animator playback.
bool jkxMultiplayerPlayer::StuckToWall( ) const {
	return GetGameTitle( ) == jkx::GAME_JK3 && health > 0 && !spectating && !predicted.lifted &&
		   !jkx::KnockedDown( predicted.hand ) && jkx::InReboundMP( predicted.jumpMove ) &&
		   gameLocal.time >= predicted.jumpMoveTime &&
		   gameLocal.time - predicted.jumpMoveTime < JumpMoveLengthMP( animator, predicted.jumpMove );
}

void jkxMultiplayerPlayer::WallEventJK3MP( int commandTime ) {
	if ( jkx::JumpMoveVoiceMP( true, predicted.jumpMove, predicted.jumpMoveTime, gameLocal.time ) ) {
		JumpCueMP( commandTime );
	} else if ( gameLocal.isServer ) {
		StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, true, NULL );
	}
	if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
		const idVec3 velocity = GetPhysics( )->GetLinearVelocity( );
		gameLocal.Printf( "JKX_WALL slot=%d time=%d move=%s energy=%d vz=%.1f yaw=%.1f\n", entityNumber, gameLocal.time,
						  jkx::JumpClip( predicted.jumpMove ), predicted.forcePower, velocity.z, viewAngles.yaw );
	}
}

static idVec3 ReboundAxisJK3MP( jkx::jumpMove_t move, const idMat3 &axis ) {
	using jkx::jumpMove_t;
	if ( move == jumpMove_t::ReboundRight || move == jumpMove_t::ReboundLeft ) {
		return move == jumpMove_t::ReboundRight ? -axis[ 1 ] : axis[ 1 ];
	}
	return move == jumpMove_t::ReboundBack ? -axis[ 0 ] : axis[ 0 ];
}

bool jkxMultiplayerPlayer::UpdateWallJK3MP( idPhysics_Player &physics, usercmd_t &cmd, bool pressed ) {
	using jkx::jumpMove_t;
	const jumpMove_t move = predicted.jumpMove;
	if ( physics.HasWalkableSupport( ) || physics.OnLadder( ) || physics.GetWaterLevel( ) >= WATERLEVEL_WAIST ||
		 ( !pressed && !jkx::InVerticalWallMoveMP( move ) ) ) {
		return false;
	}
	const idVec3  origin	= physics.GetOrigin( );
	const idMat3  axis		= idAngles( 0, viewAngles.yaw, 0 ).ToMat3( );
	const idVec3 &forward	= axis[ 0 ];
	const idVec3  velocity	= physics.GetLinearVelocity( );
	const int	  elapsed	= gameLocal.time - predicted.jumpMoveTime;
	const int	  remaining = JumpMoveLengthMP( animator, move ) - elapsed;
	if ( move == jumpMove_t::WallRunAlt && remaining > 0 ) {
		physics.SetLinearVelocity( forward * 100.0f + idVec3( 0, 0, velocity.z ) );
		cmd.forwardmove = 0;
		cmd.rightmove	= 0;
		cmd.upmove		= 0;
		return true;
	}
	if ( jkx::InReboundMP( move ) ) {
		const idVec3  toward = ReboundAxisJK3MP( move, axis );
		const trace_t wall	 = WallTrace( *this, origin, toward * 128.0f, MASK_PLAYERSOLID );
		if ( wall.fraction < 1.0f && jkx::HoldWallJK3( remaining, wall.fraction, wall.c.normal.z ) ) {
			const float adjust = move == jumpMove_t::ReboundRight	  ? -90.0f
								 : move == jumpMove_t::ReboundLeft	  ? 90.0f
								 : move == jumpMove_t::ReboundForward ? 180.0f
																	  : 0.0f;
			idAngles	facing = viewAngles;
			facing.yaw		   = wall.c.normal.ToYaw( ) + adjust;
			SetViewAngles( facing );
			physics.SetLinearVelocity( wall.c.normal * -128.0f );
			cmd.upmove		   = 0;
			predicted.jumpHeld = true;
			return true;
		}
		// Stock play releases the timed rebound automatically. The separate
		// HOLD and RELEASE clips require Raven's optional debug melee mode.
		physics.SetLinearVelocity( toward * -200.0f + idVec3( 0, 0, 840.0f / 2.5f ) );
		physics.SetKnockBack( 500, true );
		predicted.jumpStart	 = Min( origin.z, predicted.jumpStart );
		predicted.jumpHeld	 = true;
		predicted.jumping	 = true;
		jkx::SpendLevitationMP( ForceRank( "force_jump_level" ), physics.GetLinearVelocity( ).z, predicted.forcePower );
		cmd.forwardmove		 = 0;
		cmd.rightmove		 = 0;
		cmd.upmove			 = 127;
		StartJumpMove( jumpMove_t::ForceForward );
		predicted.jumpLegsOnly = true;
		WallEventJK3MP( cmd.gameTime );
		return true;
	}
	if ( move == jumpMove_t::WallRunUp ) {
		const trace_t wall = WallTrace( *this, origin, forward * 128.0f, MASK_PLAYERSOLID );
		if ( wall.fraction > 0.5f ) {
			// Lost contact may be a crest. The full standing hull must fit
			// above the lip and find a walkable surface below it.
			const idVec3 top = wall.endpos + idVec3( 0, 0, 28 );
			trace_t		 floor;
			gameLocal.TraceBounds( this, floor, top, top - idVec3( 0, 0, 64 ), physics.GetBounds( ), MASK_PLAYERSOLID,
								   this );
			if ( floor.fraction < 1.0f && jkx::CrestJK3( wall.fraction, floor.fraction, floor.c.normal.z ) ) {
				physics.SetLinearVelocity( forward * 100.0f + idVec3( 0, 0, 400 ) );
				StartJumpMove( jumpMove_t::WallRunAlt );
				predicted.jumpLegsOnly = false;
				predicted.jumpHeld	   = true;
				cmd.upmove			   = 0;
				WallEventJK3MP( cmd.gameTime );
				return true;
			}
		}
		const bool climbing = remaining > 0 && cmd.forwardmove > 0 && wall.fraction < 1.0f &&
							  jkx::WallRunSurfaceJK3( wall.c.normal.z ) &&
							  WallTrace( *this, origin, idVec3( 0, 0, 64 ), MASK_PLAYERSOLID ).fraction >= 1.0f;
		idVec3	   exit		= forward * -300.0f + idVec3( 0, 0, 200 );
		if ( climbing ) {
			idAngles facing = viewAngles;
			facing.yaw		= wall.c.normal.ToYaw( ) + 180.0f;
			SetViewAngles( facing );
			idVec3 climb = wall.c.normal * ( -128.0f * wall.fraction );
			if ( remaining > 200 ) {
				climb.z = 300.0f;
			}
			cmd.forwardmove = 0;
			if ( cmd.upmove < 0 ) {
				cmd.upmove = 0;
			}
			const idVec3 aligned = idAngles( 0, facing.yaw, 0 ).ToForward( );
			if ( !pressed || elapsed <= 400 ||
				 WallTrace( *this, origin, aligned * 16.0f, CONTENTS_SOLID | CONTENTS_BODY ).fraction >= 1.0f ) {
				physics.SetLinearVelocity( climb );
				return true;
			}
			// A second press after the entry window retains half the
			// horizontal climb velocity and adds to the vertical launch.
			exit = idVec3( climb.x * 0.5f, climb.y * 0.5f, climb.z + 200.0f ) - aligned * 300.0f;
		}
		physics.SetLinearVelocity( exit );
		StartJumpMove( jumpMove_t::WallRunEnd );
		predicted.jumpLegsOnly = climbing && weapon && weapon->GetNextAttackTime( ) > gameLocal.time;
		predicted.jumpHeld	   = true;
		cmd.upmove			   = 0;
		WallEventJK3MP( cmd.gameTime );
		return true;
	}
	if ( !pressed || jkx::InRollMP( move ) || jkx::KnockedDown( predicted.hand ) ||
		 ( jkx::SpecialJumpMP( move, true ) && move != jumpMove_t::Backflip && remaining > 0 ) ) {
		return false;
	}
	const int		  rank = ForceRank( "force_jump_level" );
	const rollGait_t &gait = rollGaits[ gameLocal.framenum % 256 ];
	if ( !OwnsCommandMP( gait, gameLocal.framenum ) ) {
		return false;
	}
	const bool saber = weapon && weapon->IsType( jkxWeaponSaber::Type );
	if ( rank >= 2 && cmd.forwardmove > 0 && gait.forwardAir && predicted.enhancement.rageRecovery < gameLocal.time &&
		 !( saber && jkx::HiltRestrictsMovementJK3( spawnArgs, "noWallRuns" ) ) ) {
		// MP has no ground-time field. Use the same walkable floor probe
		// as PM_WalkableGroundDistance, not the campaign's grace timer.
		trace_t floor;
		gameLocal.TraceBounds( this, floor, origin, origin - idVec3( 0, 0, 4096 ), physics.GetBounds( ), MASK_SOLID,
							   this );
		if ( floor.fraction < 1.0f && floor.c.normal.z >= 0.7f &&
			 jkx::RunUpJK3MP( rank, cmd.forwardmove, gait.forwardAir, floor.fraction * 4096.0f ) ) {
			const trace_t	 wall  = WallTrace( *this, origin, forward * 32.0f, MASK_SOLID );
			const jumpMove_t start = rank > 2 ? jumpMove_t::WallRunUp : jumpMove_t::WallFlipBack;
			if ( wall.fraction >= 1.0f || ( wall.c.entityNum >= MAX_CLIENTS && wall.c.normal * -forward <= 0.7f ) ||
				 !JumpMoveLengthMP( animator, start ) ||
				 ( rank > 2 && ( !JumpMoveLengthMP( animator, jumpMove_t::WallRunEnd ) ||
								 !JumpMoveLengthMP( animator, jumpMove_t::WallRunAlt ) ) ) ) {
				return false;
			}
			physics.SetLinearVelocity( rank > 2 ? idVec3( 0, 0, 420 )
												: forward * -150.0f + idVec3( 0, 0, velocity.z + 150.0f ) );
			StartJumpMove( start );
			predicted.jumpLegsOnly = rank == 2 && weapon->GetNextAttackTime( ) > gameLocal.time;
			predicted.jumpStart	   = jkx::ForceJumpZStartMP( true, origin.z );
			predicted.jumping	   = false;
			jkx::SpendLevitationMP( rank, physics.GetLinearVelocity( ).z, predicted.forcePower );
			cmd.forwardmove		   = 0;
			cmd.rightmove		   = 0;
			cmd.upmove			   = 0;
			WallEventJK3MP( cmd.gameTime );
			return true;
		}
	}
	const jumpMove_t grab =
		jkx::ReboundJK3MP( rank, cmd.forwardmove, cmd.rightmove, origin.z - predicted.jumpStart, velocity.z );
	if ( !gait.allowRebound || grab == jumpMove_t::None ||
		 ( saber && jkx::HiltRestrictsMovementJK3( spawnArgs, "noWallGrab" ) ) || !JumpMoveLengthMP( animator, grab ) ||
		 !JumpMoveLengthMP( animator, jumpMove_t::ForceForward ) ) {
		return false;
	}
	const idVec3  toward = ReboundAxisJK3MP( grab, axis );
	const trace_t wall	 = WallTrace( *this, origin, toward * 8.0f, CONTENTS_SOLID );
	if ( wall.fraction >= 1.0f || !jkx::GrabWallJK3( wall.c.normal.z, wall.c.normal * -toward,
													 wall.c.entityNum < MAX_CLIENTS, velocity * wall.c.normal ) ) {
		return false;
	}
	StartJumpMove( grab );
	predicted.jumpLegsOnly = false;
	predicted.jumping	   = false;
	WallEventJK3MP( cmd.gameTime );
	return true;
}
