// Copyright (C) 2026 JKX
// Included in namespace jkx after the Classic controls and loadout owners.
static bool PauseSiege( ) {
	return gameLocal.isMultiplayer && SiegeJK3MP( );
}

int JoinModeMP( ) {
	return AboutGameTypeMP( gameLocal.gameType, controls.academy,
							gameLocal.gameType == GAME_TDM && gameLocal.mpGame.ObjectiveRoundMP( ),
							rvDuelGameState::PowerDuel( ), HolocronMP( ), JediMasterMP( ), CaptureYsalamiriMP( ) );
}

bool controls_t::JoinVisible( int row ) const {
	return row >= 0 && row < page->GetInt( "join_count" ) &&
		   SetupGateMP( true, JoinModeMP( ), page->GetInt( va( "join%d_showcvar", row ) ),
						page->GetInt( va( "join%d_hidecvar", row ) ) );
}

static bool BallotAvailable( ) {
	// Both ingame_vote pages offer Yes and No even when no vote is
	// running. Let the server check the current ballot and electorate.
	return gameLocal.isMultiplayer && ControlsAvailable( );
}

static void BallotAction( int row ) {
	if ( ( row == 0 || row == 1 ) && BallotAvailable( ) ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, row == 0 ? "vote yes" : "vote no" );
	}
}

static bool PauseArenaAvailable( int row ) {
	if ( !gameLocal.isMultiplayer || !ArenaMenuAvailableMP( ) || CurrentForceMenuMP( ) ||
		 cvarSystem->GetCVarBool( "ui_voiceMenu" ) ) {
		return false;
	}
	switch ( row ) {
		case 0:
			return true;
		case 1:
			return JoinAvailableMP( controls.academy, gameLocal.mpGame.IsArenaCampaignMatch( ), PauseSiege( ),
									controls.page->GetInt( "join_count" ) );
		case 3: { // Player
			if ( PauseSiege( ) ) {
				return false;
			}
			const bool	  academy = gameLocal.GameVariant( ) == gameVariant_t::JK3MP;
			const idDict *page =
				gameLocal.FindEntityDefDict( academy ? "jk3/hud/player_setup" : "jk2/hud/player_setup", false );
			return page && page->GetInt( "count" ) > 0;
		}
		case 2:
			return BotRosterMP( true ) != nullptr;
		case 4: // Controls, setup and leave are routed by the parent.
		case 5:
		case 8:
			return true;
		case 6:
			return BallotAvailable( );
		case 7:
			return controls.page->GetInt( "callvote_count" ) == 16 && ProposalAvailable( );
		case 9:
		case 10:
			return PauseSiege( ) && SiegePageJK3MP( ) != nullptr;
		case 11:
			return PauseSiege( ) && VoiceMenuJK3MP( ) != nullptr;
		default:
			return false;
	}
}

static void PauseArenaAction( int row ) {
	if ( !PauseArenaAvailable( row ) ) {
		return;
	}
	switch ( row ) {
		case 3: {
			// Keep the initial join offer and ui_joined intact. The Player
			// page owns explicit team choices and their server validation.
			const idPlayer *player = gameLocal.GetLocalPlayer( );
			const int		team   = player->spectating			   ? 3
									 : player->team == TEAM_MARINE ? 1
									 : player->team == TEAM_STROGG ? 2
																   : 0;
			OpenForceMenuMP(
				team, MasteryRankMP( gameLocal.serverInfo.GetInt( "g_maxForceRank", defaultMaxForceRankMP ) ), false );
			if ( !OpenPlayerSetupMP( ) ) {
				CloseForceMenuMP( );
				return;
			}
			break;
		}
		case 2:
			// Without an argument this opens the picker and adds no bot.
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, "ui_addbot" );
			break;
		case 9:
		case 10:
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, row == 10 ? "ui_opensiegemenu ingame_objectives"
																  : "ui_opensiegemenu ingame_siegeclass" );
			break;
		case 11:
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, "voicechat" );
			break;
	}
}
