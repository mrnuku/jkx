// Copyright (C) 2026 JKX
// G_StandingAnim accepts STAND4 but it has no idle variation. Conversely
// STAND5 has a variation but cannot reach the selection switch in MP.
static const char *IdlePoseClipJK3MP( int number ) {
	switch ( number ) {
		case 1:
			return jkx::IdleClip( "BOTH_STAND1", false );
		case 2:
		case 3:
			return jkx::IdleClip( "BOTH_STAND2", number == 3 );
		case 4:
			return jkx::IdleClip( "BOTH_STAND3", false );
		default:
			return NULL;
	}
}

bool jkxMultiplayerPlayer::WriteInitialIdlePoseJK3( idBitMsg &msg ) {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 || spectating ) {
		return false;
	}
	const char *clip = IdlePoseClipJK3MP( idlePose.number );
	const int	anim = clip ? animator.GetAnim( clip ) : 0;
	if ( !anim || !idlePose.Active( predicted.life, gameLocal.time, jkx::NominalAnimLength( animator, anim ) ) ||
		 animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) != anim ||
		 animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != anim ) {
		return false;
	}
	// The reliable event queue is chronological. Date the envelope now,
	// carrying the original start separately so this never rewinds the queue
	// behind the air and other initial player events.
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_IDLE_POSE );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 9, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	msg.WriteLong( idlePose.life );
	msg.WriteByte( idlePose.number );
	msg.WriteLong( idlePose.start );
	return true;
}

void jkxMultiplayerPlayer::SendIdlePoseJK3( int pose ) {
	idlePose.Queue( predicted.life, predicted.life, pose, gameLocal.time );
	byte	 buffer[ 5 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( predicted.life );
	msg.WriteByte( pose );
	ServerSendInstanceEvent( EVENT_IDLE_POSE, &msg, false, -1 );
}

const char *jkxMultiplayerPlayer::CheckClientIdleJK3( const char *legs, bool busy, bool melee, int &start ) {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || spectating || health <= 0 ) {
		return NULL;
	}
	const int	now		 = gameLocal.time;
	const char *clip	 = IdlePoseClipJK3MP( idlePose.number );
	const int	duration = clip ? jkx::NominalAnimLength( animator, animator.GetAnim( clip ) ) : 0;
	const bool	playing	 = idlePose.Active( predicted.life, now, duration );
	if ( gameLocal.isClient && !playing ) {
		return NULL;
	}
	const bool standing = jkx::StandingAnim( legs, false );
	const bool saber	= weapon && weapon->IsType( jkxWeaponSaber::Type );
	// Bots continually press use. As in Raven's G_ActionButtonPressed,
	// neither that habit nor scoreboard and chat input counts as activity.
	int buttons = usercmd.buttons;
	if ( !gameLocal.isClient && botManager.IsBot( entityNumber ) ) {
		buttons &= ~BUTTON_USE;
	}
	const int actions =
		BUTTON_ATTACK | BUTTON_ZOOM | BUTTON_FORCE | BUTTON_FORCE_GRIP | BUTTON_FORCE_LIGHTNING | BUTTON_USE;
	const int  vitals	 = health + inventory.armor;
	const bool interrupt = GetPlayerPhysics( )->GetLinearVelocity( ) != vec3_origin || ( buttons & actions ) ||
						   usercmd.forwardmove || usercmd.rightmove || usercmd.upmove || IsZoomed( ) ||
						   predicted.usingBinoculars || !weapon || melee || GetIdealWeapon( ) != GetCurrentWeapon( ) ||
						   ( !saber && !weapon->IsReady( ) ) || NetworkChargeStart( weapon ) >= 0 ||
						   ( saber && SaberBusy( ) ) || predicted.handUntil > now || predicted.gripUntil ||
						   predicted.lightningUntil;
	if ( gameLocal.isClient ) {
		// Never draw a random variation during prediction. Only a local
		// action needs to break out before the server interruption arrives.
		if ( busy || !standing || ( IsLocalClient( ) && interrupt ) ) {
			return NULL;
		}
		start = idlePose.start;
		return clip;
	}
	if ( !gameLocal.isNewFrame ) {
		return NULL;
	}
	const bool	   brokeOut = interrupt || vitals != idleHealth;
	const bool	   held		= playing || busy || ( weapon && weapon->GetNextAttackTime( ) > now );
	const idAngles delta	= viewAngles - idleViewAngles;
	const idVec3   change( delta.pitch, delta.yaw, delta.roll );
	if ( jkx::IdleResetJK3MP( brokeOut, standing, held, change.Length( ) ) ) {
		idleViewAngles = viewAngles;
		idleHealth	   = vitals;
		jkx::ResetIdleTime( now, idleTime );
		if ( playing && brokeOut ) {
			SendIdlePoseJK3( 0 );
		} else if ( playing && !busy && standing ) {
			start = idlePose.start;
			return clip;
		}
		return NULL;
	}
	if ( !jkx::IdleDue( now, idleTime ) ) {
		return NULL;
	}
	int pose = 0;
	if ( !idStr::Cmp( legs, "BOTH_STAND1" ) ) {
		pose = 1;
	} else if ( !idStr::Cmp( legs, "BOTH_STAND2" ) ) {
		pose = gameLocal.random.RandomInt( 10 ) < 5 ? 3 : 2;
	} else if ( !idStr::Cmp( legs, "BOTH_STAND3" ) ) {
		pose = 4;
	}
	clip			 = IdlePoseClipJK3MP( pose );
	const int length = clip ? jkx::NominalAnimLength( animator, animator.GetAnim( clip ) ) : 0;
	if ( length <= 0 ) {
		return NULL;
	}
	SendIdlePoseJK3( pose );
	start	 = now;
	idleTime = now + length + gameLocal.random.RandomInt( 2001 );
	return clip;
}
