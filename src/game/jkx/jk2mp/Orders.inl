// Copyright (C) 2026 JKX
static idCVar cg_currentSelectedPlayer( "cg_currentSelectedPlayer", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
										"Index in the Outcast team overlay" );
static idCVar cg_selectedPlayer( "cg_selectedPlayer", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
								 "Selected team member slot" );
static idCVar cg_selectedPlayerName( "cg_selectedPlayerName", "", CVAR_GAME | CVAR_ARCHIVE,
									 "Selected team member name" );

struct orderJK2MP_t {
	int task;
	int deadline;
	int recipient;
	int team;
};

static orderJK2MP_t currentOrder;

struct teamListJK2MP_t {
	int slots[ 32 ];
	int count;

	explicit teamListJK2MP_t( const idPlayer &player ) : count( 0 ) {
		// CheckTeamStatus only publishes a roster to connected red/blue
		// players, even when a spectator retains the previous side locally.
		if ( player.entityNumber < 0 || player.entityNumber >= MAX_CLIENTS ||
			 !jkx::OrderRosterJK2MP( gameLocal.IsTeamGame( ), gameLocal.mpGame.IsInGame( player.entityNumber ),
									 player.wantSpectate, player.team == TEAM_MARINE || player.team == TEAM_STROGG ) ) {
			return;
		}
		// TeamplayInfoMessage sends client order so names stay put as scores change.
		for ( int i = 0; i < gameLocal.numClients && i < MAX_CLIENTS && count < 32; ++i ) {
			idPlayer *member = gameLocal.GetClientByNum( i );
			if ( member && gameLocal.mpGame.IsInGame( i ) && member->GetUserInfo( ) && !member->wantSpectate &&
				 member->team == player.team && member->GetInstance( ) == player.GetInstance( ) ) {
				slots[ count++ ] = i;
			}
		}
	}

	idPlayer *Selected( ) const {
		const int selection = cg_currentSelectedPlayer.GetInteger( );
		return selection >= 0 && selection < count ? gameLocal.GetClientByNum( slots[ selection ] ) : NULL;
	}
};

static bool OrderLeaderJK2MP( idPlayer &player ) {
	return gameLocal.isServer ? player.spawnArgs.GetBool( "teamLeader" )
							  : player.GetUserInfo( )->GetBool( "teamLeader" );
}

static void CheckOrderPendingJK2MP( idPlayer &player ) {
	if ( !currentOrder.deadline ) {
		return;
	}
	currentOrder.deadline = 0;
	if ( gameLocal.gameType != GAME_CTF || player.wantSpectate || currentOrder.team != player.team ||
		 gameLocal.GetDemoState( ) != DEMO_NONE || gameLocal.isRepeater ) {
		return;
	}
	const teamListJK2MP_t list( player );
	idPlayer			 *selected = list.Selected( );
	// Never redirect an outstanding private order to a replacement client.
	if ( !jkx::OrderRecipientJK2MP( currentOrder.recipient, cg_currentSelectedPlayer.GetInteger( ), list.count,
									selected ? gameLocal.GetSpawnId( selected ) : -1 ) ||
		 ( selected != &player && !OrderLeaderJK2MP( player ) ) ) {
		return;
	}
	const char *orders[] = { "offense", "defend", "patrol", "followme", "returnflag", "followflagcarrier", "camp" };
	const int	index	 = currentOrder.task - 1;
	if ( !selected ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "vsay_team %s", orders[ index ] ) );
	} else if ( selected == &player ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "teamtask %d", currentOrder.task ) );
		// CG_CheckOrderPending uses ongetflag here. Direct taskRetrieve uses onreturnflag.
		const char *voice = currentOrder.task == 5 ? "ongetflag" : taskCommandsJK2MP[ index ].voice;
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "vsay_team %s", voice ) );
	} else {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "vtell %d %s", selected->entityNumber, orders[ index ] ) );
	}
}

static void Cmd_OrderJK2MP( const idCmdArgs &args ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK2MP || gameLocal.GetDemoState( ) != DEMO_NONE ||
		 gameLocal.isRepeater ) {
		return;
	}
	const char *name = args.Argv( 0 );
	const bool	next = !idStr::Icmp( name, "nextTeamMember" );
	if ( next || !idStr::Icmp( name, "prevTeamMember" ) ) {
		CheckOrderPendingJK2MP( *player );
		const teamListJK2MP_t list( *player );
		cg_currentSelectedPlayer.SetInteger(
			jkx::SelectMemberJK2MP( cg_currentSelectedPlayer.GetInteger( ), list.count, next ) );
		idPlayer *selected = list.Selected( );
		if ( selected ) {
			cg_selectedPlayer.SetInteger( selected->entityNumber );
			cg_selectedPlayerName.SetString( selected->GetUserInfo( )->GetString( "ui_name" ) );
			currentOrder.task =
				selected == player ? teamtask.GetInteger( ) : selected->GetUserInfo( )->GetInt( "teamtask" );
		} else {
			cg_selectedPlayerName.SetString( common->GetLocalizedString( "#str_989901" ) );
		}
		return;
	}
	if ( !idStr::Icmp( name, "nextOrder" ) ) {
		rvGameState *state = gameLocal.mpGame.GetGameState( );
		if ( gameLocal.gameType != GAME_CTF || !state || player->wantSpectate || player->team < 0 ||
			 player->team >= TEAM_MAX ) {
			return;
		}
		const teamListJK2MP_t list( *player );
		idPlayer			 *selected = list.Selected( );
		if ( ( !selected && cg_currentSelectedPlayer.GetInteger( ) != list.count ) ||
			 ( selected != player && !OrderLeaderJK2MP( *player ) ) ) {
			return;
		}
		rvCTFGameState *ctf	   = static_cast<rvCTFGameState *>( state );
		currentOrder.task	   = jkx::NextOrderJK2MP( currentOrder.task, ctf->GetFlagState( player->team ) == FS_TAKEN,
													  ctf->GetFlagState( 1 - player->team ) == FS_TAKEN );
		currentOrder.recipient = selected ? gameLocal.GetSpawnId( selected ) : -1;
		currentOrder.team	   = player->team;
		currentOrder.deadline  = gameLocal.time + 3000;
	}
}

struct voiceAliasJK2MP_t {
	const char *command;
	const char *request;
};

static const voiceAliasJK2MP_t voiceAliasesJK2MP[] = {
	{ "tauntKillInsult", "vsay kill_insult" },
	{ "tauntPraise", "vsay praise" },
	{ "tauntTaunt", "vtaunt" },
	{ "tauntDeathInsult", "vsay death_insult" },
	// The shipped console alias misspells kill_gauntlet. Preserve its rejected request.
	{ "tauntGauntlet", "vsay kill_guantlet" },
	{ "taskOwnFlag", "vsay_team ihaveflag" },
	// The separate +button5..10 gestures are disabled in PM_Gesture.
	// Without a loaded .voice bank acceptLeader stays at its initialized slot and
	// there is no valid acceptOrderTime that could change the player's teamtask.
	{ "confirmOrder", "vtell 0 yes" },
	{ "denyOrder", "vtell 0 no" } };

static void Cmd_VoiceAliasJK2MP( const idCmdArgs &args ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK2MP || gameLocal.GetDemoState( ) != DEMO_NONE ||
		 gameLocal.isRepeater || !gameLocal.GetLocalPlayer( ) ) {
		return;
	}
	for ( const voiceAliasJK2MP_t &alias : voiceAliasesJK2MP ) {
		if ( !idStr::Icmp( args.Argv( 0 ), alias.command ) ) {
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, alias.request );
			return;
		}
	}
}
