// Copyright (C) 2026 JKX
// G_WriteSessionData stores spectator state and the target index. Native
// clients can return in a different order. Remember both ends of the old
// view so a new occupant of the same slot never inherits disclosure.
struct followSessionMP_t {
	jkx::saberSession_t identity;
	int					spawnId	   = -1;
	int					targetId   = -1;
	int					target	   = -1;
	int					rank	   = 0;
	int					cursor	   = 0;
	bool				scoreboard = false;
	bool				pending	   = false;
};

static followSessionMP_t followSessions[ MAX_CLIENTS ];

void jkxMultiplayerPlayer::ClearFollowMP( int slot ) {
	followSessions[ slot ] = followSessionMP_t( );
}

void jkxMultiplayerPlayer::SaveFollowMP( int slot ) {
	if ( slot < 0 || slot >= MAX_CLIENTS || !gameLocal.isServer || !gameLocal.isMultiplayer ||
		 !gameLocal.mpGame.IsInGame( slot ) || gameLocal.mpGame.IsManagedMatch( ) ) {
		return;
	}
	const idPlayer *player = gameLocal.GetClientByNum( slot );
	if ( !player || !player->IsType( jkxMultiplayerPlayer::Type ) ) {
		return;
	}
	followSessionMP_t &saved = followSessions[ slot ];
	saved					 = followSessionMP_t( );
	saved.identity			 = jkx::SavedSessionIdentityMP( slot );
	saved.spawnId			 = gameLocal.GetSpawnId( player );
	if ( player->spectating && player->wantSpectate && !player->initialJoinPending ) {
		saved.rank		 = player->spawnArgs.GetInt( "followRank" );
		saved.cursor	 = player->spawnArgs.GetInt( "followCursor" );
		saved.scoreboard = player->forceScoreBoard && !player->forceScoreBoardTime;
		saved.target	 = player->spectator;
		saved.targetId	 = player->RetainedFollowTargetMP( );
		saved.pending	 = true;
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_FOLLOW save slot=%d target=%d spawn=%d rank=%d\n", slot, saved.target,
							  saved.targetId, saved.rank );
		}
	}
}

void jkxMultiplayerPlayer::PrepareFollowMP( int slot ) {
	// ServerClientConnect clears userinfo. Restore voluntary spectators before
	// the initial auto-join decision, without admitting a first-time visitor.
	const followSessionMP_t &saved = followSessions[ slot ];
	if ( saved.pending && saved.identity.Matches( jkx::SessionIdentityMP( slot ) ) &&
		 gameLocal.serverInfo.GetBool( "si_spectators", "1" ) ) {
		gameLocal.userInfo[ slot ].SetBool( "ui_joined", true );
		gameLocal.userInfo[ slot ].Set( "ui_spectate", "Spectate" );
	}
}

void jkxMultiplayerPlayer::RestoreFollowMP( int slot ) {
	followSessionMP_t &saved = followSessions[ slot ];
	if ( !saved.pending ) {
		return;
	}
	saved.pending	 = false;
	idPlayer *player = gameLocal.GetClientByNum( slot );
	if ( !player || !player->wantSpectate || !saved.identity.Matches( jkx::SessionIdentityMP( slot ) ) ) {
		return;
	}
	player->spawnArgs.SetInt( "followRank", saved.rank );
	player->spawnArgs.SetInt( "followCursor", saved.cursor );
	if ( saved.scoreboard ) {
		player->ForceScoreboard( true, 0 );
	}
	if ( !saved.rank && saved.targetId != -1 && saved.target >= 0 && saved.target < MAX_CLIENTS &&
		 saved.target != slot ) {
		player->spawnArgs.SetBool( "resumeFollow", true );
	}
}

void jkxMultiplayerPlayer::ResumeFollowMP( idPlayer &player ) {
	if ( !player.spawnArgs.GetBool( "resumeFollow" ) ) {
		return;
	}
	const followSessionMP_t &saved = followSessions[ player.entityNumber ];
	const int				 slot  = saved.target;
	if ( slot < 0 || slot >= MAX_CLIENTS || !player.wantSpectate ||
		 !saved.identity.Matches( jkx::SessionIdentityMP( player.entityNumber ) ) ||
		 saved.targetId != followSessions[ slot ].spawnId ) {
		player.spawnArgs.Delete( "resumeFollow" );
		return;
	}
	// An in-place restart marks every player spectating before releasing
	// active players into the arena. Wait for that handoff, even if the
	// target is already connected and has a lower client number.
	const idPlayer *target = gameLocal.GetClientByNum( slot );
	if ( !gameLocal.mpGame.IsInGame( slot ) || !target || ( target->spectating && !target->wantSpectate ) ) {
		return;
	}
	player.spawnArgs.Delete( "resumeFollow" );
	if ( followSessions[ slot ].identity.Matches( jkx::SessionIdentityMP( slot ) ) ) {
		player.RestoreFollowTargetMP( slot );
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_FOLLOW resume slot=%d target=%d spectator=%d\n", player.entityNumber, slot,
							  player.spectator );
		}
	}
}
