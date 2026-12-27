// Included in namespace jkx by Controls.inl. The local menu supplies
// choices only. CallVote_f and the server still validate every request.
static bool ProposalAvailable( ) {
	return gameLocal.isMultiplayer && ControlsAvailable( ) && !gameLocal.mpGame.IsManagedMatch( ) &&
		   !gameLocal.mpGame.IsArenaCampaignMatch( );
}

static int ProposalIdentity( int slot ) {
	const idEntity *entity = gameLocal.entities[ slot ];
	return entity && entity->IsType( idPlayer::Type ) && gameLocal.mpGame.IsInGame( slot )
			   ? gameLocal.GetSpawnId( entity )
			   : 0;
}

static void ProposalPlayersMP( bool refresh ) {
	const int selected = controls.choice[ 3 ];
	const int id =
		selected >= 0 && selected < controls.proposalPlayers.Num( ) ? controls.proposalPlayers[ selected ] : 0;
	controls.proposalRefresh = gameLocal.realClientTime + 3000;
	controls.proposalPlayers.Clear( );
	controls.proposalPlayerNames.Clear( );
	// Raven's player feeder strips colors. Preserve the selected player
	// across refreshes by spawn ID, never by row or display label.
	for ( int slot = 0; slot < gameLocal.numClients && slot < MAX_CLIENTS; ++slot ) {
		const int identity = ProposalIdentity( slot );
		if ( !identity ) {
			continue;
		}
		idStr name = gameLocal.userInfo[ slot ].GetString( "ui_name" );
		name.RemoveColors( );
		if ( name.Length( ) ) {
			controls.proposalPlayers.Append( identity );
			controls.proposalPlayerNames.Append( name );
		}
	}
	if ( refresh ) {
		controls.choice[ 3 ] = controls.proposalPlayers.FindIndex( id );
		controls.first[ 3 ]	 = Min( controls.first[ 3 ], ProposalLimitMP( controls.proposalPlayers.Num( ) ) );
	}
}

static void LoadProposal( ) {
	controls.proposalHover	= -1;
	controls.proposalExited = false;
	controls.row			= -1;
	controls.proposalModes.Clear( );
	controls.proposalMaps.Clear( );
	controls.proposalMapNames.Clear( );
	controls.proposalPlayers.Clear( );
	controls.proposalPlayerNames.Clear( );
	if ( !ProposalAvailable( ) ) {
		return;
	}

	// ui_netGametype indexes a list, but voteGame transmits the retail
	// enum. Show special FFA rules only with an eligible installed arena.
	const gameVariant_t variant = gameLocal.GameVariant( );
	for ( int mode = 0; mode < 10; ++mode ) {
		if ( VoteModeMP( variant, mode ) == voteModeMP_t::TEAM && gameLocal.mpGame.ObjectiveRoundMP( ) &&
			 !ProposalTeamModeMP( false ) ) {
			continue;
		}
		if ( VoteModeMP( variant, mode ) != voteModeMP_t::INVALID ||
			 ( variant == gameVariant_t::JK2MP && mode == 8 && ProposalCaptureMP( true ) ) ||
			 ( ( mode == 1 || mode == 2 ) && ProposalFreeModeMP( mode ) ) ||
			 ( variant == gameVariant_t::JK3MP && ( mode == 4 || ( mode == 7 && ProposalTeamModeMP( true ) ) ) ) ) {
			controls.proposalModes.Append( mode );
		}
	}

	const mpMapDatabase &maps	 = mpMapHost.Database( );
	const int			 current = maps.Find( gameLocal.GetMapName( ) );
	for ( int index = 0; index < maps.Num( ); ++index ) {
		if ( index != current && ProposalMapMP( index ) ) {
			controls.proposalMaps.Append( maps.Entry( index )->token );
			controls.proposalMapNames.Append( mpMapHost.DisplayName( index ) );
		}
	}

	ProposalPlayersMP( false );
}

static bool ProposalAction( int row, int index ) {
	if ( !ProposalAvailable( ) ) {
		return false;
	}
	idCmdArgs args;
	args.AppendArg( "callvote" );
	switch ( row ) {
		case 4:
			args.AppendArg( "map_restart" );
			break;
		case 5:
			args.AppendArg( "nextmap" );
			break;
		case 6:
			args.AppendArg( "g_doWarmup" );
			args.AppendArg( "1" );
			break;
		case 8:
			if ( index < 0 || index >= controls.proposalModes.Num( ) ) {
				return false;
			}
			args.AppendArg( "g_gametype" );
			args.AppendArg( va( "%d", controls.proposalModes[ index ] ) );
			break;
		case 11: {
			if ( index < 0 || index >= controls.proposalMaps.Num( ) ) {
				return false;
			}
			const mpMapDatabase &maps	= mpMapHost.Database( );
			const int			 target = maps.Find( controls.proposalMaps[ index ] );
			if ( target < 0 || target == maps.Find( gameLocal.GetMapName( ) ) || !ProposalMapMP( target ) ) {
				return false;
			}
			args.AppendArg( "map" );
			args.AppendArg( maps.Entry( target )->token );
			break;
		}
		case 14: {
			if ( index < 0 || index >= controls.proposalPlayers.Num( ) ) {
				return false;
			}
			// A disconnect can leave the same client number occupied by
			// somebody else. Recheck before the native kick request packs
			// its own identity for server validation.
			idEntityPtr<idPlayer> player;
			if ( !player.SetSpawnId( controls.proposalPlayers[ index ] ) ) {
				return false;
			}
			const int slot = player.GetEntityNum( );
			if ( slot >= gameLocal.numClients || slot >= MAX_CLIENTS || !gameLocal.mpGame.IsInGame( slot ) ) {
				return false;
			}
			args.AppendArg( "clientkick" );
			args.AppendArg( va( "%d", slot ) );
			break;
		}
		default:
			return false;
	}
	idMultiplayerGame::CallVote_f( args );
	return true;
}
