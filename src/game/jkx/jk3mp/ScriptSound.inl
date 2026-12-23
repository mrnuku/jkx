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
	const int output = cue == jkx::scriptSoundJK3MP_t::GLOBAL  ? scriptGlobalChannel
					   : cue == jkx::scriptSoundJK3MP_t::VOICE ? SND_CHANNEL_VOICE
															   : SND_CHANNEL_ANY;
	StartSoundShader( shader, output, 0, true, NULL );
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
