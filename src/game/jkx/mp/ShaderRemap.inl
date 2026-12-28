// Copyright (C) 2026 JKX
// Both MP games send the activation offset in the shader state, not the
// time a client connects or receives it. Only the map entity number and
// original server time need to cross the wire; the map owns the names.
static bool ArenaShaderState( ) {
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	return variant == jkx::gameVariant_t::JK2MP || variant == jkx::gameVariant_t::JK3MP;
}

static const char *ShaderBinding( int sourceIndex ) {
	return gameLocal.world && sourceIndex >= 0 ? gameLocal.world->spawnArgs.GetString( va( "remap_%d", sourceIndex ) )
											   : "";
}

static float ShaderOffset( int activation ) {
	// Match BuildShaderStateConfig's %5.2f conversion to seconds.
	const float seconds = float( activation * 0.001 );
	return float( atof( va( "%5.2f", seconds ) ) );
}

static void TraceShaderRemap( const char *phase, int slot, int arena, const jkx::shaderRemap_t &entry,
							  const char *material = NULL, const char *destination = NULL ) {
	if ( !cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		return;
	}
	idList<idStr> binding;
	if ( !material ) {
		idStr::Split( ShaderBinding( entry.sourceIndex ), binding, ' ', '\0' );
		if ( binding.Num( ) < 4 ) {
			return;
		}
		material	= binding[ 3 ];
		destination = binding[ 2 ];
	}
	gameLocal.Printf( "JKX_REMAP %s slot=%d arena=%d source=%d ms=%d offset=%.2f material=%s destination=%s\n", phase,
					  slot, arena, entry.sourceIndex, entry.time, ShaderOffset( entry.time ), material, destination );
}

static void SendShaderRemap( const jkx::shaderRemap_t &entry, int instance, int clientNum, const idEntity *source ) {
	byte	 buffer[ MAX_GAME_MESSAGE_SIZE ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( gameLocal.world ), 32 );
	msg.WriteByte( idWorldspawn::EVENT_SHADER_REMAP );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 9, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByte( instance );
	msg.WriteLong( entry.sourceIndex );
	msg.WriteLong( entry.time );
	if ( source ) {
		gameLocal.ServerSendInstanceReliableMessageExcluding( source, -1, msg );
	} else {
		networkSystem->ServerSendReliableMessage( clientNum, msg );
	}
}

void rvInstance::ResetShaderState( ) {
	// MapShutdown removes the local player before it releases the arenas.
	if ( shaderState.count && gameRenderWorld &&
		 ( gameLocal.GameState( ) == GAMESTATE_SHUTDOWN || gameLocal.isClient ||
		   ( gameLocal.isListenServer && gameLocal.GetLocalPlayer( ) &&
			 gameLocal.GetLocalPlayer( )->GetInstance( ) == instanceID ) ) ) {
		gameRenderWorld->SetMaterialRemap( NULL, NULL, 0.0f );
	}
	shaderState.count = 0;
}

void rvInstance::ApplyShaderState( int first ) const {
	// CG_ShaderStateChanged replays in insertion order. Later entries may
	// use the same destination, whose clock belongs to the last such entry.
	idList<idStr> fields;
	for ( int i = first; i < shaderState.count; ++i ) {
		const jkx::shaderRemap_t &entry = shaderState.entries[ i ];
		idStr::Split( ShaderBinding( entry.sourceIndex ), fields, ' ', '\0' );
		if ( fields.Num( ) < 4 ) {
			continue;
		}
		const idMaterial *destination = declManager->FindMaterial( fields[ 2 ], false );
		if ( !destination ) {
			gameLocal.Warning( "Missing shader remap destination '%s'", fields[ 2 ].c_str( ) );
			continue;
		}
		const float offset	= ShaderOffset( entry.time );
		const bool	restore = !fields[ 0 ].Icmp( fields[ 1 ] );
		for ( int j = 3; j < fields.Num( ); ++j ) {
			const idMaterial *material = declManager->FindMaterial( fields[ j ], false );
			if ( material ) {
				const idMaterial *replacement = restore ? material : destination;
				gameRenderWorld->SetMaterialRemap( material, replacement, offset );
				TraceShaderRemap( "apply", i, spawnInstanceID, entry, material->GetName( ), replacement->GetName( ) );
			} else {
				gameLocal.Warning( "Missing shader remap source '%s'", fields[ j ].c_str( ) );
			}
		}
	}
}

void rvInstance::SendShaderState( int clientNum ) const {
	if ( !ArenaShaderState( ) || !gameLocal.world ) {
		return;
	}
	if ( gameLocal.isListenServer && gameLocal.GetLocalPlayer( ) &&
		 gameLocal.GetLocalPlayer( )->entityNumber == clientNum ) {
		gameRenderWorld->SetMaterialRemap( NULL, NULL, 0.0f );
		ApplyShaderState( 0 );
		return;
	}
	// ServerSendEvent has no saved-event list. Only the joining client
	// should receive this instance's current bindings.
	for ( int i = 0; i < shaderState.count; ++i ) {
		TraceShaderRemap( "replay", i, instanceID, shaderState.entries[ i ] );
		SendShaderRemap( shaderState.entries[ i ], instanceID, clientNum, NULL );
	}
}

void rvInstance::AddShaderRemap( int sourceIndex, int time, const idEntity *source ) {
	const char *binding = ShaderBinding( sourceIndex );
	const int	length	= idStr::FindChar( binding, ' ' );
	if ( length <= 0 ) {
		return;
	}
	int slot = 0;
	while ( slot < shaderState.count ) {
		const char *previous = ShaderBinding( shaderState.entries[ slot ].sourceIndex );
		if ( !idStr::Icmpn( binding, previous, length + 1 ) ) {
			break;
		}
		++slot;
	}
	// An arsenal pickup may dispatch through both the item and its weapon
	// wrapper. A second identical activation has no new shader state.
	if ( slot < shaderState.count && shaderState.entries[ slot ].sourceIndex == sourceIndex &&
		 shaderState.entries[ slot ].time == time ) {
		return;
	}
	if ( !shaderState.AddRemap( slot, sourceIndex, time ) ) {
		return;
	}
	if ( source ) {
		TraceShaderRemap( "server", slot, instanceID, shaderState.entries[ slot ] );
		SendShaderRemap( shaderState.entries[ slot ], instanceID, -1, source );
	}
	if ( gameLocal.isClient || ( gameLocal.isListenServer && gameLocal.GetLocalPlayer( ) &&
								 gameLocal.GetLocalPlayer( )->GetInstance( ) == instanceID ) ) {
		ApplyShaderState( slot );
	}
}

void jkx::RemapTargetShader( const idEntity &source ) {
	if ( !gameLocal.isServer || !ArenaShaderState( ) || !gameLocal.world ) {
		return;
	}
	const int index	   = source.spawnArgs.GetInt( "q3_source_entity", "-1" );
	const int instance = source.GetInstance( );
	if ( index >= 0 && instance >= 0 && instance < gameLocal.GetNumInstances( ) && gameLocal.GetInstance( instance ) ) {
		gameLocal.GetInstance( instance )->AddShaderRemap( index, gameLocal.time, &source );
	}
}

bool idWorldspawn::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event == EVENT_MISSILE_SPEED || event == EVENT_MISSILE_GRAVITY_SPEED ) {
		ReceiveMissileSpeedMP( msg, event == EVENT_MISSILE_GRAVITY_SPEED );
		return true;
	}
	if ( event == EVENT_BRUSH_CHUNKS ) {
		jkx::ReceiveBrushChunks( msg );
		return true;
	}
	if ( event == EVENT_TELEPORT_PULSE ) {
		jkxTeleporter::ReceivePulse( msg );
		return true;
	}
	if ( event == EVENT_SCRIPT_SOUND ) {
		ReceiveScriptSoundJK3MP( msg );
		return true;
	}
	if ( event == EVENT_AMBIENT_SET ) {
		ReceiveAmbientSet( msg );
		return true;
	}
	if ( event != EVENT_SHADER_REMAP ) {
		return idEntity::ClientReceiveEvent( event, time, msg );
	}
	if ( gameLocal.isClient && ArenaShaderState( ) && gameLocal.world == this && msg.GetRemainingReadBits( ) == 72 &&
		 gameLocal.GetNumInstances( ) && gameLocal.GetInstance( 0 ) ) {
		const int instance	 = msg.ReadByte( );
		const int index		 = msg.ReadLong( );
		const int activation = msg.ReadLong( );
		// A client populates only instance zero with the selected arena's
		// entities. Ignore a delayed event from the previous arena.
		if ( instance == gameLocal.GetInstance( 0 )->GetSpawnInstanceID( ) && index >= 0 && activation >= 0 &&
			 activation <= time ) {
			gameLocal.GetInstance( 0 )->AddShaderRemap( index, activation, NULL );
		}
	}
	return true;
}
