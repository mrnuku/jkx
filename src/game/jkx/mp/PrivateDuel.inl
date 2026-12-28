// Copyright (C) 2026 JKX
#include "PrivateDuel.h"

// Keep the replicated slot compact. The server additionally checks the
// spawn identity so a reconnect cannot inherit a challenge or a win.
static jkxMultiplayerPlayer *PrivateDuelClientMP( const jkxMultiplayerPlayer &owner, int slot ) {
	if ( slot < 0 || slot >= gameLocal.numClients || slot == owner.entityNumber ) {
		return NULL;
	}
	idPlayer *client = gameLocal.GetClientByNum( slot );
	if ( !client || !client->IsType( jkxMultiplayerPlayer::Type ) || client->GetInstance( ) != owner.GetInstance( ) ) {
		return NULL;
	}
	return static_cast<jkxMultiplayerPlayer *>( client );
}

static jkxMultiplayerPlayer *PrivateDuelOpponentMP( const jkxMultiplayerPlayer &owner ) {
	jkxMultiplayerPlayer *other = PrivateDuelClientMP( owner, owner.spawnArgs.GetInt( "privateDuelOpponent" ) - 1 );
	if ( !other || other->spawnArgs.GetInt( "privateDuelOpponent" ) != owner.entityNumber + 1 ||
		 owner.spawnArgs.GetInt( "privateDuelSpawn" ) != gameLocal.GetSpawnId( other ) ||
		 other->spawnArgs.GetInt( "privateDuelSpawn" ) != gameLocal.GetSpawnId( &owner ) ) {
		return NULL;
	}
	return other;
}

void jkxMultiplayerPlayer::EngageDuelMP( ) {
	if ( !gameLocal.isServer || health <= 0 || spectating || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	const int  now	= gameLocal.time;
	const bool duel = gameLocal.gameType == GAME_DUEL || gameLocal.gameType == GAME_TOURNEY;
	// A chair or deployed E-Web replaces WP_SABER with WP_EMPLACED_GUN
	// in Raven. The native mount retains the previous weapon underneath.
	const bool saber = !OperatingGun( ) && GetCurrentWeapon( ) == 2 && weapon && weapon->IsType( jkxWeaponSaber::Type );
	if ( !jkx::CanChallengeMP( g_privateDuel.GetBool( ), gameLocal.IsTeamGame( ), duel, saber,
							   predicted.flight.rank != 0, spawnArgs.GetInt( "privateDuelOpponent" ) != 0,
							   spawnArgs.GetInt( "privateDuelUntil" ), now ) ) {
		return;
	}
	// Both releases reserve the arena for one private duel and give other
	// players a turn. OpenJK Academy comments out these two checks.
	if ( spawnArgs.GetInt( "privateDuelCooldown" ) > now ) {
		return;
	}
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		const jkxMultiplayerPlayer *client = PrivateDuelClientMP( *this, i );
		if ( client && client->spawnArgs.GetInt( "privateDuelOpponent" ) ) {
			return;
		}
	}

	// Cmd_EngageDuel_f starts at ps.origin but adds viewheight to the end.
	trace_t		 trace;
	const idVec3 end = CommandEyePosition( ) + viewAngles.ToForward( ) * jkx::DUEL_RANGE;
	gameLocal.TracePoint( this, trace, jkx::OutcastActorOrigin( *this ), end, MASK_PLAYERSOLID, this );
	if ( trace.fraction >= 1.0f ) {
		return;
	}
	jkxMultiplayerPlayer *other = PrivateDuelClientMP( *this, trace.c.entityNum );
	if ( !other || other->spectating ) {
		return;
	}
	const bool armed = !other->OperatingGun( ) && other->GetCurrentWeapon( ) == 2 && other->weapon &&
					   other->weapon->IsType( jkxWeaponSaber::Type );
	if ( !jkx::DuelTargetMP( other->health, armed, other->predicted.flight.rank != 0,
							 other->spawnArgs.GetInt( "privateDuelOpponent" ) != 0 ) ) {
		return;
	}
	const bool accepted = jkx::CanAcceptMP( other->spawnArgs.GetInt( "privateDuelChallenge" ), entityNumber + 1,
											other->spawnArgs.GetInt( "privateDuelUntil" ), now ) &&
						  other->spawnArgs.GetInt( "privateDuelSpawn" ) == gameLocal.GetSpawnId( this ) &&
						  other->spawnArgs.GetInt( "privateDuelLife" ) == predicted.life;
	// The invited player may answer even after recently finishing a duel.
	const bool reset = other->spawnArgs.GetInt( "privateDuelCooldown" ) != 0;
	other->spawnArgs.SetInt( "privateDuelCooldown", 0 );
	spawnArgs.SetInt( "privateDuelResult", 0 );
	spawnArgs.SetInt( "privateDuelSpawn", gameLocal.GetSpawnId( other ) );
	spawnArgs.SetInt( "privateDuelLife", other->predicted.life );
	spawnArgs.SetInt( "privateDuelChallenge", accepted ? 0 : other->entityNumber + 1 );
	if ( accepted ) {
		spawnArgs.SetInt( "privateDuelOpponent", other->entityNumber + 1 );
		other->spawnArgs.SetInt( "privateDuelOpponent", entityNumber + 1 );
		other->spawnArgs.SetInt( "privateDuelChallenge", 0 );
		other->spawnArgs.SetInt( "privateDuelUntil", now + jkx::DUEL_COUNTDOWN_MS );
		jkxMultiplayerPlayer *players[] = { this, other };
		for ( jkxMultiplayerPlayer *actor : players ) {
			actor->LeaveEmplaced( );
			if ( actor->spawnArgs.GetBool( "saber_active", "1" ) &&
				 static_cast<jkxWeaponSaber *>( actor->weapon )->SetSaberActive( false ) ) {
				actor->weapon->nextAttackTime = now + 400;
			}
		}
	}
	// Raven's final assignment also runs on acceptance. The acceptor
	// keeps five seconds until the challenger draws both blades at two.
	spawnArgs.SetInt( "privateDuelUntil", now + jkx::DUEL_CHALLENGE_MS );
	predicted.hand		= jkx::handExtend_t::Taunt;
	predicted.handUntil = now + 1000;
	spawnArgs.SetInt( "privateDuelGestureUntil", predicted.handUntil );
	SendPrivateDuelMP( );
	if ( accepted || reset ) {
		other->SendPrivateDuelMP( );
	}
}

void jkxMultiplayerPlayer::UpdatePrivateDuelMP( ) {
	if ( !gameLocal.isServer ) {
		return;
	}
	const int now = gameLocal.time;
	if ( !spawnArgs.GetInt( "privateDuelOpponent" ) ) {
		const int challenge = spawnArgs.GetInt( "privateDuelChallenge" );
		if ( challenge ) {
			const jkxMultiplayerPlayer *other = PrivateDuelClientMP( *this, challenge - 1 );
			if ( now > spawnArgs.GetInt( "privateDuelUntil" ) || health <= 0 || spectating || !other ||
				 other->spectating || other->health <= 0 ||
				 gameLocal.GetSpawnId( other ) != spawnArgs.GetInt( "privateDuelSpawn" ) ||
				 other->predicted.life != spawnArgs.GetInt( "privateDuelLife" ) ) {
				EndPrivateDuelMP( false );
			}
		}
		return;
	}
	// PM_Weapon clears emplacedIndex again if a use landed during a duel.
	if ( UsingEmplaced( ) ) {
		LeaveEmplaced( );
	}
	spawnArgs.SetInt( "privateDuelCooldown", now + jkx::DUEL_COOLDOWN_MS );
	jkxMultiplayerPlayer *other = PrivateDuelOpponentMP( *this );
	if ( !other || spectating || other->spectating || spawnArgs.GetInt( "privateDuelLife" ) != other->predicted.life ||
		 other->spawnArgs.GetInt( "privateDuelLife" ) != predicted.life ) {
		EndPrivateDuelMP( false );
		return;
	}
	if ( health <= 0 || other->health <= 0 ) {
		// Resolve in the player update rather than inside Killed so two
		// deaths in one frame can produce a draw.
		jkxMultiplayerPlayer *loser = health <= 0 ? this : other;
		if ( jkx::DuelDeathReadyMP( loser->health <= 0, loser->duelDeathFrame, gameLocal.framenum ) ) {
			loser->EndPrivateDuelMP( true );
		}
		return;
	}
	if ( jkx::DuelSeparatedMP( ( GetPhysics( )->GetOrigin( ) - other->GetPhysics( )->GetOrigin( ) ).Length( ) ) ) {
		for ( int i = 0; i < gameLocal.numClients; ++i ) {
			const idPlayer *viewer = gameLocal.GetClientByNum( i );
			if ( viewer && viewer->GetInstance( ) == GetInstance( ) ) {
				gameLocal.mpGame.CenterPrint( i, "#str_989897" );
			}
		}
		EndPrivateDuelMP( false );
		return;
	}
	const int until = spawnArgs.GetInt( "privateDuelUntil" );
	if ( !until || jkx::DuelCountdownMP( until, now ) ) {
		return;
	}
	jkxMultiplayerPlayer *players[] = { this, other };
	for ( jkxMultiplayerPlayer *actor : players ) {
		if ( actor->weapon && actor->weapon->IsType( jkxWeaponSaber::Type ) &&
			 actor->spawnArgs.GetInt( "privateDuelUntil" ) &&
			 static_cast<jkxWeaponSaber *>( actor->weapon )->SetSaberActive( true ) ) {
			actor->spawnArgs.SetInt( "privateDuelUntil", 0 );
			actor->SendPrivateDuelMP( );
			BeginDuelNoticeMP( *actor );
		}
	}
}

void jkxMultiplayerPlayer::EndPrivateDuelMP( bool lost ) {
	if ( !gameLocal.isServer ||
		 ( !spawnArgs.GetInt( "privateDuelOpponent" ) && !spawnArgs.GetInt( "privateDuelChallenge" ) ) ) {
		return;
	}
	jkxMultiplayerPlayer *other	   = PrivateDuelOpponentMP( *this );
	const bool			  finished = lost && other && !spectating && !other->spectating;
	const bool			  draw	   = finished && other->health <= 0;
	if ( finished && !draw ) {
		// The survivor earns full health without losing existing overheal.
		other->health	   = jkx::DuelSurvivorHealthMP( other->health, other->inventory.maxHealth );
		const int duration = g_spawnInvulnerability.GetInteger( );
		if ( duration > 0 ) {
			other->invulnerableTimer = gameLocal.time + Min( duration, idMath::INT_MAX - Max( gameLocal.time, 0 ) );
		}
	}
	if ( other && d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_DUEL_FINISH actor=%d peer=%d finished=%d draw=%d peerHealth=%d\n", entityNumber,
						  other->entityNumber, int( finished ), int( draw ), other->health );
	}
	if ( finished ) {
		// Native client parameters preserve localized names and include
		// spectators in this arena, without leaking a result to other arenas.
		for ( int i = 0; i < gameLocal.numClients; ++i ) {
			const idPlayer *viewer = gameLocal.GetClientByNum( i );
			if ( !viewer || viewer->GetInstance( ) != GetInstance( ) ) {
				continue;
			}
			if ( draw ) {
				gameLocal.mpGame.CenterPrint( i, "#str_989895" );
			} else {
				gameLocal.mpGame.CenterPrint( i, "#str_989896", idMultiplayerGame::CPARM_CLIENT, other->entityNumber,
											  idMultiplayerGame::CPARM_CLIENT, entityNumber );
			}
		}
	}
	jkxMultiplayerPlayer *players[] = { this, other };
	for ( jkxMultiplayerPlayer *actor : players ) {
		if ( !actor ) {
			continue;
		}
		actor->spawnArgs.SetInt( "privateDuelOpponent", 0 );
		actor->spawnArgs.SetInt( "privateDuelChallenge", 0 );
		actor->spawnArgs.SetInt( "privateDuelUntil", 0 );
		actor->spawnArgs.SetInt( "privateDuelSpawn", 0 );
		actor->spawnArgs.SetInt( "privateDuelLife", 0 );
		actor->spawnArgs.SetInt( "privateDuelGestureUntil", 0 );
		actor->spawnArgs.SetInt( "privateDuelResult", !finished ? 0 : draw ? 3 : actor == this ? 2 : 1 );
		actor->SendPrivateDuelMP( );
	}
}
