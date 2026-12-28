// Copyright (C) 2026 JKX
void idEntity::Event_ArenaPrint( const char *text ) {
	if ( !gameLocal.isMultiplayer || !ScriptReceiver( *this ) ) {
		return;
	}
	const char *message = jkx::CenterPrintJK3MP( text );
	if ( message ) {
		jkx::UseTargetPrint( NULL, message, 0, GetInstance( ) );
	}
	if ( *text != '!' ) {
		gameLocal.DPrintf( "%s\n", text );
	}
}

// Only TRACK_CHANNEL sounds follow a moving actor. G_SoundTempEntity
// snaps the other cues at dispatch and links that point for the PVS.
// A voice task belongs to the receiver even when its emitter does not.
static void SendScriptSoundJK3MP( const idEntity &owner, const idSoundShader *shader, jkx::scriptSoundJK3MP_t cue ) {
	idVec3 origin = owner.GetPhysics( )->GetOrigin( );
	if ( owner.IsType( idActor::Type ) ) {
		origin.z += owner.GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
	}
	origin.SnapInt( );
	const int area = gameLocal.pvs.GetPVSArea( origin );
	if ( area < 0 ) {
		return;
	}
	byte	 buffer[ 24 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.WriteByte( GAME_UNRELIABLE_MESSAGE_EVENT );
	msg.WriteLong( gameLocal.GetSpawnId( gameLocal.world ) );
	msg.WriteByte( idWorldspawn::EVENT_SCRIPT_SOUND );
	msg.WriteByte( owner.GetInstance( ) );
	msg.WriteByte( int( cue ) );
	idGameLocal::WriteDecl( msg, shader );
	msg.WriteFloat( origin.x );
	msg.WriteFloat( origin.y );
	msg.WriteFloat( origin.z );
	gameLocal.SendUnreliableMessagePVS( msg, &owner, area );

	// SendUnreliableMessagePVS excludes the listen server.
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( local && local->GetInstance( ) == owner.GetInstance( ) ) {
		const pvsHandle_t pvs	  = gameLocal.GetClientPVS( local, PVS_NORMAL );
		const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, area );
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( visible ) {
			jkx::SoundAtSpot( origin, shader,
							  cue == jkx::scriptSoundJK3MP_t::VOICE ? SND_CHANNEL_VOICE : SND_CHANNEL_ANY );
		}
	}
}

void idWorldspawn::ReceiveScriptSoundJK3MP( const idBitMsg &msg ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !gameLocal.isClient || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !local ||
		 msg.GetRemainingReadBits( ) != 144 || !gameLocal.GetNumInstances( ) || !gameLocal.GetInstance( 0 ) ) {
		return;
	}
	const int instance = msg.ReadByte( );
	const int cue	   = msg.ReadByte( );
	if ( !jkx::LocalScriptSoundJK3MP( cue, instance, gameLocal.GetInstance( 0 )->GetSpawnInstanceID( ),
									  local->GetInstance( ) ) ) {
		return;
	}
	const idSoundShader *shader = static_cast<const idSoundShader *>( idGameLocal::ReadDecl( msg, DECL_SOUND ) );
	if ( !shader ) {
		return;
	}
	idVec3 origin;
	for ( int i = 0; i < 3; ++i ) {
		origin[ i ] = msg.ReadFloat( );
		if ( !( idMath::Fabs( origin[ i ] ) <= MAX_WORLD_COORD ) ) {
			return;
		}
	}
	if ( jkx::LogEnabled( d_icarus, 2 ) ) {
		gameLocal.Printf( "JKX_SCRIPT_SOUND cue=%d shader=%s at=%s\n", cue, shader->GetName( ), origin.ToString( 0 ) );
	}
	jkx::SoundAtSpot( origin, shader,
					  cue == int( jkx::scriptSoundJK3MP_t::VOICE ) ? SND_CHANNEL_VOICE : SND_CHANNEL_ANY );
}

void idEntity::Event_ArenaSound( const char *sample, const char *channel ) {
	if ( !gameLocal.isMultiplayer || !ScriptReceiver( *this ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	const bool voice	  = !idStr::Icmp( channel, "CHAN_VOICE" );
	const bool otherVoice = !idStr::Icmp( channel, "CHAN_VOICE_ATTEN" ) || !idStr::Icmp( channel, "CHAN_VOICE_GLOBAL" );
	const jkx::scriptSoundJK3MP_t cue =
		jkx::ScriptSoundJK3MP( voice, otherVoice, !idStr::Icmp( channel, "CHAN_ANNOUNCER" ),
							   IsType( jkxScriptRunner::Type ), cvarSystem->GetCVarFloat( "timescale" ) );
	if ( cue == jkx::scriptSoundJK3MP_t::SKIP ) {
		idThread::ReturnInt( 0 );
		return;
	}
	const idSoundShader *shader = declManager->FindSound( sample, false );
	if ( !shader || shader->IsImplicit( ) ) {
		gameLocal.Warning( "JKX_ARENA_SOUND_INVALID '%s' on '%s'", sample, GetName( ) );
		idThread::ReturnInt( 0 );
		return;
	}
	if ( cue == jkx::scriptSoundJK3MP_t::GLOBAL ) {
		StartSoundShader( shader, scriptGlobalChannel, 0, true, NULL );
	} else {
		SendScriptSoundJK3MP( *this, shader, cue );
	}
	int token = 0;
	if ( voice || otherVoice ) {
		// Q3_TaskIDSet completes the previous voice. The dedicated server
		// receives no playback duration or client-side completion callback.
		token = jkx::NextVoiceToken( spawnArgs.GetInt( "voiceTaskToken" ) );
		spawnArgs.SetInt( "voiceTaskToken", token );
	}
	idThread::ReturnInt( token );
}

void idEntity::SendScriptLoopsJK3MP( int clientNum ) {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || clientNum < 0 ||
		 clientNum >= MAX_CLIENTS || !gameLocal.entities[ clientNum ] ) {
		return;
	}
	const idEntity *viewer = gameLocal.entities[ clientNum ];
	for ( idEntity *owner = gameLocal.spawnedEntities.Next( ); owner; owner = owner->spawnNode.Next( ) ) {
		if ( owner->GetInstance( ) != viewer->GetInstance( ) || !owner->spawnArgs.FindKey( "scriptLoopSound" ) ) {
			continue;
		}
		const idSoundShader *shader = declManager->FindSound( owner->spawnArgs.GetString( "scriptLoopSound" ), false );
		if ( !shader || shader->IsImplicit( ) ) {
			continue;
		}
		if ( gameLocal.isListenServer && viewer == gameLocal.GetLocalPlayer( ) ) {
			owner->StartSoundShader( shader, scriptLoopChannel, SSF_LOOPING, false, NULL );
			continue;
		}
		// Replay the current decl and channel, never a history of starts
		// and stops. A replaced or freed owner cannot leak a stale loop.
		byte	 buffer[ MAX_EVENT_PARAM_SIZE ];
		idBitMsg msg;
		msg.Init( buffer, sizeof( buffer ) );
		msg.BeginWriting( );
		msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
		msg.WriteLong( gameLocal.GetSpawnId( owner ) );
		msg.WriteByte( EVENT_STARTSOUNDSHADER );
		msg.WriteLong( gameLocal.time );
		msg.WriteBits( 5, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
		msg.WriteByteAlign( );
		idGameLocal::WriteDecl( msg, shader );
		msg.WriteByte( scriptLoopChannel );
		networkSystem->ServerSendReliableMessage( clientNum, msg );
	}
}
