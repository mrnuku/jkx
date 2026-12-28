// Copyright (C) 2026 JKX
// PM_Weapon calls TryGrapple on the server only. A compact, life-tagged
// event lets both clients display the server's chosen continuation without
// allocating space in every player snapshot or trusting a client clip name.
static const char *const grappleClipsMP[] = {
	"BOTH_KYLE_GRAB",	  "BOTH_KYLE_MISS",		"BOTH_KYLE_PA_1",	  "BOTH_KYLE_PA_2",	   "BOTH_PLAYER_PA_1",
	"BOTH_PLAYER_PA_2",	  "BOTH_A7_KICK_F",		"BOTH_A7_KICK_B",	  "BOTH_A7_KICK_R",	   "BOTH_A7_KICK_L",
	"BOTH_A7_KICK_F_AIR", "BOTH_A7_KICK_B_AIR", "BOTH_A7_KICK_R_AIR", "BOTH_A7_KICK_L_AIR" };

static constexpr int grappleClipCountMP = sizeof( grappleClipsMP ) / sizeof( grappleClipsMP[ 0 ] );

int jkxMultiplayerPlayer::GrappleUntilMP( ) const {
	if ( !grappleUntil || grappleLife != predicted.life || health <= 0 || spectating ) {
		return 0;
	}
	const int now = GestureTime( );
	return now >= grappleStart && now < grappleUntil ? grappleUntil : 0;
}

bool jkxMultiplayerPlayer::GrappleHoldMP( int &start ) {
	const int now = GestureTime( );
	if ( health <= 0 || spectating ||
		 !jkx::GrappleHoldJK3MP( grapplePose, grappleLife, predicted.life, grappleStart, grappleUntil, now ) ) {
		return false;
	}
	// Both channels must resume at the same beat on a delayed first event.
	grappleSubmitted = true;
	start			 = gameLocal.time - ( now - grappleStart );
	return true;
}

bool jkxMultiplayerPlayer::GrappleChannelsMP( ) {
	if ( !GrappleUntilMP( ) || grapplePose >= 6 ) {
		return false;
	}
	// Contact runs before UpdateAnimState. Either partner may have already
	// thought this frame, so wait for the first submission of this request.
	if ( !grappleSubmitted ) {
		return true;
	}
	const int anim = animator.GetAnim( grappleClipsMP[ grapplePose ] );
	return anim && animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == anim &&
		   animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) == anim;
}

const char *jkxMultiplayerPlayer::GrapplePoseMP( ) const {
	if ( !GrappleUntilMP( ) ) {
		return NULL;
	}
	// Touchdown ends the aerial pose even if the attack still gates input.
	if ( grapplePose >= 10 && HasWalkableSupport( ) ) {
		return NULL;
	}
	return grappleClipsMP[ grapplePose ];
}

static void WriteGrappleMP( idBitMsg &msg, int life, int start, int end, int pose ) {
	msg.WriteLong( life );
	msg.WriteLong( start );
	msg.WriteLong( end );
	msg.WriteByte( pose );
}

void jkxMultiplayerPlayer::SendGrappleMP( ) {
	static_assert( EVENT_GRAPPLE < 256 && MAX_EVENT_PARAM_SIZE >= 13 );
	byte	 buffer[ 13 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	WriteGrappleMP( msg, grappleLife, grappleStart, grappleUntil, grapplePose );
	ServerSendInstanceEvent( EVENT_GRAPPLE, &msg, false, -1 );
}

bool jkxMultiplayerPlayer::WriteInitialGrappleMP( idBitMsg &msg ) const {
	if ( !GrappleUntilMP( ) ) {
		return false;
	}
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_GRAPPLE );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 13, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	WriteGrappleMP( msg, grappleLife, grappleStart, grappleUntil, grapplePose );
	return true;
}

bool jkxMultiplayerPlayer::SetGrapplePoseMP( const char *clip, int extraTime ) {
	if ( !gameLocal.isServer || !clip || health <= 0 || spectating || GetGameTitle( ) != jkx::GAME_JK3 ) {
		return false;
	}
	int pose = 0;
	while ( pose < grappleClipCountMP && idStr::Icmp( clip, grappleClipsMP[ pose ] ) ) {
		++pose;
	}
	const int anim = pose < grappleClipCountMP ? animator.GetAnim( clip ) : 0;
	if ( !anim ) {
		return false;
	}
	const int duration = jkx::NominalAnimLength( animator, anim ) + extraTime;
	if ( duration <= 0 || duration > 30000 ) {
		return false;
	}
	if ( weapon ) {
		if ( !idStr::Icmpn( clip, "BOTH_PLAYER_PA_", 15 ) && weapon->IsType( jkxWeaponSaber::Type ) &&
			 spawnArgs.GetBool( "saber_active", "1" ) ) {
			static_cast<jkxWeaponSaber *>( weapon )->SetSaberActive( false );
		}
		weapon->nextAttackTime = gameLocal.time + duration;
	}
	grappleLife		 = predicted.life;
	grappleSubmitted = false;
	grapplePose		 = pose;
	grappleStart	 = gameLocal.time;
	grappleUntil	 = grappleStart + duration;
	SendGrappleMP( );
	return true;
}

void jkxMultiplayerPlayer::ShortenGrappleMP( int remaining ) {
	if ( gameLocal.isServer && GrappleUntilMP( ) && remaining >= 0 && grappleUntil > gameLocal.time + remaining ) {
		grappleUntil = gameLocal.time + remaining;
		if ( weapon ) {
			weapon->nextAttackTime = grappleUntil;
		}
		SendGrappleMP( );
	}
}

bool jkxMultiplayerPlayer::TryMeleeSpecialMP( ) {
	if ( !g_debugMelee.GetBool( ) || IsInVehicle( ) || GetCurrentWeapon( ) != 12 || GetGameTitle( ) != jkx::GAME_JK3 ) {
		return false;
	}
	if ( GrappleUntilMP( ) || WeaponHandActive( ) || !weapon || weapon->GetNextAttackTime( ) > gameLocal.time ) {
		return true;
	}
	if ( usercmd.buttons & BUTTON_ATTACK ) {
		// BOTH_KYLE_GRAB holds the extended hand an additional half second.
		if ( gameLocal.isServer && SetGrapplePoseMP( "BOTH_KYLE_GRAB", 500 ) ) {
			BreakSpawnProtection( );
		}
	} else {
		const jkx::saberMoveName_t kick = SaberKickMP( true, false );
		if ( kick != jkx::LS_NONE ) {
			const char *clip = jkx::saberMoveData[ kick ].anim;
			if ( gameLocal.isServer ) {
				SetGrapplePoseMP( clip, 0 );
			} else if ( IsLocalClient( ) && animator.GetAnim( clip ) ) {
				// Unlike the paired grab the directional kick is predicted.
				predictedKickMP = true;
				grappleLife		= predicted.life;
				grappleStart	= gameLocal.time;
				grappleUntil	= grappleStart + jkx::NominalAnimLength( animator, animator.GetAnim( clip ) );
				grapplePose = kick >= jkx::LS_KICK_F_AIR ? 10 + kick - jkx::LS_KICK_F_AIR : 6 + kick - jkx::LS_KICK_F;
				weapon->nextAttackTime = grappleUntil;
			}
		}
	}
	return true;
}
