// Copyright (C) 2026 JKX
// WP_SaberStartMissileBlockCheck collects an enemy to watch in the same
// box as incoming missiles. Skipping missile defence does not skip gaze.
idActor *jkxMultiplayerPlayer::FindLookTargetJK3( ) {
	if ( spectating || health <= 0 || KnockedDown( ) || ( weapon && weapon->GetNextAttackTime( ) > gameLocal.time ) ) {
		return NULL;
	}
	const idVec3   origin  = jkx::OutcastActorOrigin( *this );
	const idBounds box	   = idBounds( origin ).Expand( 256.0f );
	const idVec3   eyes	   = GetEyePosition( );
	const idDict  *primary = jkx::SaberDefinition( spawnArgs.GetString( "sab_primary" ) );
	if ( primary && !primary->GetBool( "blocking", "1" ) ) {
		return NULL;
	}
	idActor	 *best	   = NULL;
	float	  distance = 0.0f;
	idEntity *nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( this, box, MASK_ALL, nearby, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *other = nearby[ i ];
		if ( other == this || other->health <= 0 || other->GetInstance( ) != GetInstance( ) || other->IsHidden( ) ||
			 !box.IntersectsBounds( other->GetPhysics( )->GetAbsBounds( ) ) ) {
			continue;
		}
		// Academy OnSameTeam does not assign a player's team to ordinary NPCs.
		if ( other->IsType( jkxMultiplayerPlayer::Type ) ) {
			jkxMultiplayerPlayer *player = static_cast<jkxMultiplayerPlayer *>( other );
			if ( player->spectating || OnSameTeam( *this, *player ) ||
				 ( jkx::TrickActiveMP( player->predicted.trickUntil, gameLocal.time ) &&
				   ( player->predicted.trickTargets & jkx::MindTrickBit( entityNumber ) ) ) ) {
				continue;
			}
		} else if ( !other->IsType( jkxNPC::Type ) ||
					!idStr::Icmp( other->spawnArgs.GetString( "npc_class" ), "vehicle" ) ) {
			continue;
		}
		idActor		*candidate = static_cast<idActor *>( other );
		const idVec3 point	   = jkx::OutcastActorOrigin( *candidate );
		const float	 range	   = ( point - origin ).Length( );
		if ( best && range >= distance ) {
			continue;
		}
		trace_t trace;
		gameLocal.TracePoint( this, trace, eyes, point, MASK_PLAYERSOLID, this );
		if ( trace.fraction == 1.0f || trace.c.entityNum == other->entityNumber ) {
			best	 = candidate;
			distance = range;
		}
	}
	return best;
}

idActor *jkxMultiplayerPlayer::LookTargetJK3( ) const {
	if ( !lookTarget.spawnId || lookTarget.life != predicted.life ) {
		return NULL;
	}
	idEntityPtr<idEntity> ref;
	if ( !ref.SetSpawnId( lookTarget.spawnId ) ) {
		return NULL;
	}
	idEntity *entity = ref.GetEntity( );
	if ( !entity || entity == this || entity->health <= 0 || entity->fl.networkStale || entity->IsHidden( ) ||
		 entity->GetInstance( ) != GetInstance( ) ) {
		return NULL;
	}
	if ( entity->IsType( jkxNPC::Type ) ) {
		return lookTarget.CanResolve( predicted.life, true, 0 ) ? static_cast<jkxNPC *>( entity ) : NULL;
	}
	if ( !entity->IsType( jkxMultiplayerPlayer::Type ) ) {
		return NULL;
	}
	jkxMultiplayerPlayer *target = static_cast<jkxMultiplayerPlayer *>( entity );
	if ( target->spectating || !lookTarget.CanResolve( predicted.life, false, target->predicted.life ) ) {
		return NULL;
	}
	return target;
}

void jkxMultiplayerPlayer::WriteLookTargetJK3( idBitMsg &msg ) const {
	msg.WriteLong( lookTarget.life );
	msg.WriteLong( lookTarget.spawnId );
	msg.WriteLong( lookTarget.targetLife );
}

bool jkxMultiplayerPlayer::WriteInitialLookJK3( idBitMsg &msg ) {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || spectating || health <= 0 || !LookTargetJK3( ) ) {
		return false;
	}
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_LOOK_TARGET );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 12, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	WriteLookTargetJK3( msg );
	return true;
}

void jkxMultiplayerPlayer::UpdateLookTargetJK3( bool aim ) {
	idActor	 *target = aim ? FindLookTargetJK3( ) : NULL;
	const int spawn	 = target ? gameLocal.GetSpawnId( target ) : 0;
	const int life	 = target && target->IsType( jkxMultiplayerPlayer::Type )
						   ? static_cast<jkxMultiplayerPlayer *>( target )->predicted.life
						   : 0;
	if ( lookTarget.Matches( predicted.life, spawn, life ) || ( !target && lookTarget.life != predicted.life ) ) {
		return;
	}
	lookTarget = { predicted.life, spawn, life };
	byte	 buffer[ 12 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	WriteLookTargetJK3( msg );
	ServerSendInstanceEvent( EVENT_LOOK_TARGET, &msg, false, -1 );
}

bool jkxMultiplayerPlayer::CorrectMotionMP( ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const idAnimBlend *lower = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const idAnimBlend *upper = animator.CurrentAnim( ANIMCHANNEL_TORSO );
	if ( academy && ( KnockedDown( ) || lower->AnimNum( ) == upper->AnimNum( ) ) ) {
		return false;
	}
	if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
		const jkx::saberMoveName_t move = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).Current( );
		if ( academy ? jkx::SaberInSpecialJK3MP( move ) : move >= jkx::LS_A_BACKSTAB && move <= jkx::LS_A_FLIP_SLASH ) {
			return false;
		}
	}
	const char *legs = lower->AnimFullName( );
	const char *torso = upper->AnimFullName( );
	const jkx::flipPoseMP_t pose = jkx::FlipPoseMP( legs, academy );
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), true );
	return !pose.flipping && !pose.special && !jkx::FlipPoseMP( torso, academy ).special &&
		   !jkx::SpinningSaberMovement( legs, academy ) && !jkx::SpinningSaberMovement( torso, academy ) &&
		   !jkx::SpecialAttackForVariant( legs, variant ) && !jkx::SpecialAttackForVariant( torso, variant ) &&
		   idStr::Icmpn( legs, "BOTH_ROLL_", 10 ) != 0;
}

void jkxMultiplayerPlayer::ResetBodyPoseMP( ) {
	// CG_ResetPlayerEntity seeds torso pitch from the incoming orientation.
	// Do not carry the old idle dead band or target smoothing over a cut.
	poseLife   = predicted.life;
	poseFrame  = -1;
	torsoPitch = { viewAngles.pitch, false };
	lastHeadAngles.Zero( );
	lookTime = 0;
}

void jkxMultiplayerPlayer::ApplyBodyPoseMP( bool aim, const idAngles &correction, float legTurn, int direction ) {
	const bool academy	 = GetGameTitle( ) == jkx::GAME_JK3;
	const bool dedicated = !gameLocal.isClient && !gameLocal.GetLocalPlayer( );
	if ( poseLife != predicted.life ) {
		ResetBodyPoseMP( );
	}
	// Prediction and visual smoothing can visit the same pose several times.
	const bool advance = gameLocal.isNewFrame && poseFrame != gameLocal.framenum;
	if ( advance ) {
		poseFrame = gameLocal.framenum;
		if ( academy && !gameLocal.isClient ) {
			UpdateLookTargetJK3( aim );
		}
	}
	const char *const joints[] = { "lower_lumbar", "upper_lumbar", "thoracic", "cervical", "cranium" };
	const int count = academy ? 5 : 3;
	idAngles angles[ 5 ];
	if ( aim && academy ) {
		angles[ 0 ].Set( correction.pitch * 0.4f, correction.yaw * 0.45f, correction.roll * 0.45f );
		angles[ 1 ].Set( correction.pitch * 0.4f, correction.yaw * 0.35f, correction.roll * 0.35f );
		angles[ 2 ] = correction * 0.2f;
		if ( advance ) {
			idActor *target = LookTargetJK3( );
			idAngles look = viewAngles;
			if ( target ) {
				look = ( target->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).ToAngles( );
				lookTime = gameLocal.time + 1000;
			}
			// CG_G2PlayerAngles keeps the gaze level. BG_UpdateLookAngles
			// smooths the return for a second after losing the target.
			look.pitch = 0.0f;
			look -= viewAngles;
			look.Normalize180( );
			const float limit[] = { 50.0f, 70.0f, 30.0f };
			for ( int i = 0; i < 3; ++i ) {
				lastHeadAngles[ i ] = jkx::LookAngleJK3MP( lastHeadAngles[ i ], look[ i ], limit[ i ], lookTime > gameLocal.time );
			}
			lastHeadAngles.Normalize180( );
		}
		// BG_G2ClientNeckAngles applies tighter asymmetric anatomical
		// limits after smoothing. The limits must not feed back into it.
		const float				  pitch = idMath::ClampFloat( -25.0f, 50.0f, lastHeadAngles.pitch );
		const jkx::lookYawJK3MP_t yaw	= jkx::LookYawJK3MP( lastHeadAngles.yaw, angles[ 2 ].yaw );
		const float				  roll	= idMath::ClampFloat( -10.0f, 10.0f, lastHeadAngles.roll );
		angles[ 2 ].pitch				= jkx::ChestAngleJK3MP( angles[ 2 ].pitch, pitch * 0.4f );
		angles[ 2 ].yaw					= yaw.chest;
		angles[ 2 ].roll				= jkx::ChestAngleJK3MP( angles[ 2 ].roll, roll * 0.1f );
		angles[ 3 ].Set( pitch * 0.2f, yaw.neck, roll * 0.3f );
		angles[ 4 ].Set( pitch * 0.4f, yaw.head, roll * 0.6f );
	} else if ( aim ) {
		if ( advance && !dedicated ) {
			const char *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
			const char *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
			const bool idle = !idStr::Icmp( legs, "BOTH_STAND1" ) && !idStr::Icmpn( torso, "TORSO_WEAPONREADY", 17 );
			torsoPitch.Update( viewAngles.pitch, idle, gameLocal.msec );
		}
		const float pitch = ( dedicated ? viewAngles.pitch : torsoPitch.angle ) - jkx::LegPitchJK2MP( GetPhysics( )->GetLinearVelocity( ).x );
		const bool moving = GetPhysics( )->GetLinearVelocity( ).LengthSqr( ) > 0.0f;
		const float yaw = ( dedicated || moving ? jkx::MovementTorsoYawJK2MP( direction ) : 0.0f ) - legTurn;
		// Q4's Motion joint includes the root swing. G2 samples it with
		// zero model angles and applies the leg turn separately above.
		const float motion = idMath::AngleNormalize180( correction.yaw + legTurn );
		for ( int i = 0; i < 3; ++i ) {
			const float weight = i == 2 ? 0.4f : 0.3f;
			angles[ i ].Set( pitch * weight, jkx::SpineYawJK2MP( correction.pitch, motion, i == 2 ) + yaw * weight, 0.0f );
		}
	}
	for ( int i = 0; i < count; ++i ) {
		const jointHandle_t joint = animator.GetJointHandle( joints[ i ] );
		if ( joint == INVALID_JOINT ) {
			continue;
		}
		if ( aim ) {
			// G2's POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z in Q4 joint space.
			const idAngles &turn = angles[ i ];
			animator.SetJointAxis( joint, JOINTMOD_LOCAL, idAngles( turn.pitch, turn.roll, turn.yaw ).ToMat3( ) );
		} else {
			animator.ClearJoint( joint );
		}
	}
	if ( advance && aim && d_predictionLog.GetBool( ) && ( gameLocal.framenum & 7 ) == 0 ) {
		const idActor	   *target = academy ? LookTargetJK3( ) : NULL;
		const jointHandle_t lower = animator.GetJointHandle( joints[ 0 ] );
		const jointHandle_t upper = animator.GetJointHandle( joints[ 1 ] );
		const jointHandle_t motion = animator.GetJointHandle( "Motion" );
		gameLocal.Printf( "JKX_BODY_POSE slot=%d life=%d target=%d channels=%d/%d/%d pitch=%.2f yaw=%.2f head=%.2f "
						  "weapon=%d fixed=%d gait=%s\n",
						  entityNumber, predicted.life, target ? target->entityNumber : -1,
						  lower == INVALID_JOINT ? -1 : animator.GetChannelForJoint( lower ),
						  upper == INVALID_JOINT ? -1 : animator.GetChannelForJoint( upper ),
						  motion == INVALID_JOINT ? -1 : animator.GetChannelForJoint( motion ),
						  angles[ 2 ].pitch, angles[ 2 ].yaw, academy ? angles[ 4 ].yaw : 0.0f, GetCurrentWeapon( ),
						  int( cvarSystem->GetCVarBool( "g_fixRunWalkAnims" ) ),
						  animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) );
	}
}
