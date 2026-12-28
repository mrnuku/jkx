// Copyright (C) 2026 JKX
// Raven packs every beneficiary into one transient EV_TEAM_POWER at
// the caster. The PVS is the caster's, even for sounds on remote allies.
void jkxMultiplayerPlayer::SendTeamPowerMP( bool heal, unsigned int recipients, bool absorb ) {
	static_assert( MAX_CLIENTS <= 32 && EVENT_TEAM_POWER < 256 );
	if ( !gameLocal.isServer || !recipients ) {
		return;
	}
	byte	 buffer[ 11 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_UNRELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_TEAM_POWER );
	msg.WriteByte( absorb ? 3 : heal ? 1 : 2 );
	msg.WriteBits( recipients, 32 );
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	gameLocal.SendUnreliableMessagePVS( msg, this, gameLocal.pvs.GetPVSArea( origin ) );

	// The native PVS sender excludes the listen server's own view.
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !gameLocal.isListenServer || !viewer || viewer->GetInstance( ) != GetInstance( ) ) {
		return;
	}
	const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( viewer->GetEyePosition( ) );
	const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, origin );
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( visible ) {
		idBitMsg local;
		local.Init( msg.GetData( ) + 6, 5 );
		local.SetSize( 5 );
		local.BeginReading( );
		ReceiveTeamPowerMP( local );
	}
}

void jkxMultiplayerPlayer::ReceiveTeamPowerMP( const idBitMsg &msg ) {
	if ( msg.GetRemainingReadBits( ) != 40 ) {
		return;
	}
	const int		   effect	  = msg.ReadByte( );
	const unsigned int recipients = msg.ReadBits( 32 );
	// PDSOUND_ABSORBHIT occupies the same one-second channel as team
	// healing and replenishment but draws a blue personal shield.
	if ( effect == 3 && GetGameTitle( ) == jkx::GAME_JK3 && recipients == ( 1u << entityNumber ) ) {
		ClearTeamPowerMP( );
		absorbFlashUntil = gameLocal.time + 1000;
		return;
	}
	if ( effect != 1 && effect != 2 ) {
		return;
	}
	for ( int i = 0; i < MAX_CLIENTS; ++i ) {
		if ( !jkx::TeamPowerSelectedMP( recipients, i ) ) {
			continue;
		}
		idPlayer *player = gameLocal.GetClientByNum( i );
		if ( !player || player == this || !player->IsType( jkxMultiplayerPlayer::Type ) ||
			 player->GetInstance( ) != GetInstance( ) ) {
			continue;
		}
		jkxMultiplayerPlayer &target = *static_cast<jkxMultiplayerPlayer *>( player );
		target.absorbFlashUntil		 = 0;
		target.teamPowerHeal		 = effect == 1;
		target.teamPowerUntil		 = gameLocal.time + 1000;
		target.StartSound( target.teamPowerHeal ? "snd_teamheal" : "snd_teamforce", SND_CHANNEL_ANY, 0, false, NULL );
	}
}

void jkxMultiplayerPlayer::ClearTeamPowerMP( ) {
	if ( teamPowerHandle >= 0 ) {
		gameRenderWorld->FreeEntityDef( teamPowerHandle );
		teamPowerHandle = -1;
	}
	teamPowerUntil = 0;
	absorbFlashUntil = 0;
}

void jkxMultiplayerPlayer::PresentTeamPowerMP( ) {
	if ( !teamPowerUntil || !gameLocal.isNewFrame ) {
		return;
	}
	const int	alpha	 = jkx::TeamPowerAlphaMP( teamPowerUntil - gameLocal.time );
	const char *material = spawnArgs.GetString( "mtr_teamPower" );
	if ( !alpha || !*material ) {
		ClearTeamPowerMP( );
		return;
	}
	const int			  handle = GetModelDefHandle( );
	const renderEntity_t *body	 = handle >= 0 ? gameRenderWorld->GetRenderEntity( handle ) : NULL;
	if ( !body || !body->hModel || !body->joints || IsHidden( ) || spectating ) {
		if ( teamPowerHandle >= 0 ) {
			gameRenderWorld->FreeEntityDef( teamPowerHandle );
			teamPowerHandle = -1;
		}
		return;
	}
	// CG_Player submits a second tinted body. Keep regular skin, shock
	// overlay and view suppression under their existing owners.
	renderEntity_t shell				  = *body;
	shell.customShader					  = declManager->FindMaterial( material );
	shell.overlayShader					  = NULL;
	shell.callback						  = NULL;
	shell.callbackData					  = NULL;
	shell.noShadow						  = true;
	shell.noDynamicInteractions			  = true;
	shell.shaderParms[ SHADERPARM_RED ]	  = 0.0f;
	shell.shaderParms[ SHADERPARM_GREEN ] = teamPowerHeal ? 1.0f : 0.0f;
	shell.shaderParms[ SHADERPARM_BLUE ]  = teamPowerHeal ? 0.0f : 1.0f;
	shell.shaderParms[ SHADERPARM_ALPHA ] = alpha / 255.0f;
	if ( teamPowerHandle < 0 ) {
		teamPowerHandle = gameRenderWorld->AddEntityDef( &shell );
	} else {
		gameRenderWorld->UpdateEntityDef( teamPowerHandle, &shell );
	}
}
