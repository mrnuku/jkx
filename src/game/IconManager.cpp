//----------------------------------------------------------------
// IconManager.cpp
//
// Copyright 2002-2004 Raven Software
//----------------------------------------------------------------

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"
#include "IconManager.h"
#include "jkx/gamesys/TargetMP.h"
#include "jkx/jk3mp/Siege.h"

static idCVar cg_drawFriend( "cg_drawFriend", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							 "Show allied player markers in Jedi Knight arenas" );

static void ArenaIcons( idPlayer &viewer, rvIcon *friends, rvIcon *status, bool academy ) {
	const bool		powerDuel = academy && rvDuelGameState::PowerDuel( );
	const bool		teamGame  = gameLocal.IsTeamGame( );
	const idDict   *siege =
		academy && jkx::SiegeJK3MP( ) ? MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) ) : NULL;
	const idPlayer *master	  = jkx::JediMasterMP( ) ? jkx::FindMasterMP( viewer.GetInstance( ) ) : NULL;
	const idMat3   &axis	  = viewer.GetRenderView( )->viewaxis;
	idPlayer	   *subject	  = &viewer;
	if ( viewer.spectating && viewer.spectator >= 0 && viewer.spectator < MAX_CLIENTS ) {
		idEntity *follow = gameLocal.entities[ viewer.spectator ];
		if ( follow && follow->IsType( idPlayer::Type ) && !follow->fl.networkStale &&
			 follow->GetInstance( ) == viewer.GetInstance( ) && !static_cast<idPlayer *>( follow )->spectating ) {
			subject = static_cast<idPlayer *>( follow );
		}
	}
	for ( int i = 0; i < MAX_CLIENTS; ++i ) {
		idEntity *actor = gameLocal.entities[ i ];
		if ( !actor || !actor->IsType( jkxMultiplayerPlayer::Type ) || actor->fl.networkStale || actor->IsHidden( ) ||
			 actor->GetInstance( ) != viewer.GetInstance( ) || static_cast<idPlayer *>( actor )->spectating ) {
			friends[ i ].FreeIcon( );
			status[ i ].FreeIcon( );
			continue;
		}
		jkxMultiplayerPlayer &player = *static_cast<jkxMultiplayerPlayer *>( actor );
		const char			 *symbol = NULL;
		if ( cg_drawFriend.GetBool( ) && subject != &player && player.health > 0 ) {
			if ( teamGame &&
				 jkx::FriendIconMP( subject->spectating, player.team == subject->team, false, false, false ) ) {
				symbol = player.team == TEAM_MARINE ? ( academy ? "jk3/classic/team_red" : "jk2/classic/team_red" )
													: ( academy ? "jk3/classic/team_blue" : "jk2/classic/team_blue" );
				if ( siege ) {
					const char *key	 = player.team == TEAM_MARINE ? "siege1_friendlyShader" : "siege2_friendlyShader";
					const char *ally = siege->GetString( key );
					if ( *ally && declManager->FindMaterial( ally, false ) ) {
						symbol = ally;
					}
				}
			} else if ( powerDuel && subject->IsType( jkxMultiplayerPlayer::Type ) &&
						jkx::FriendIconMP(
							subject->spectating, false, true, jkx::RoleForIconMP( player ) == jkx::duelTeam_t::DOUBLE,
							jkx::SameDuelRoleMP( *static_cast<jkxMultiplayerPlayer *>( subject ), player ) ) ) {
				symbol = "jk3/classic/pduel_icon_double";
			} else if ( master && master != subject && master != &player ) {
				symbol = academy ? "jk3/classic/team_red" : "jk2/classic/team_red";
			}
		}
		// Native player origins are at the feet, 24 below Raven's lerpOrigin.
		const idVec3 point = player.GetRenderEntity( )->origin + idVec3( 0, 0, 72 );
		friends[ i ].UpdateStatusIcon( symbol, point, axis, 0 );
		const char *message =
			academy ? jkx::StatusIconJK3MP( player.MindTrickHidden( ), player.isLagged,
											player.spawnArgs.GetInt( "vChatTime" ) > gameLocal.time, player.isChatting )
					: NULL;
		status[ i ].UpdateStatusIcon( message, point, axis, subject == &player ? i + 1 : 0 );
	}
}

rvIconManager	iconManagerLocal;
rvIconManager*	iconManager = &iconManagerLocal;

/*
===============================================================================

	rvIconManager

===============================================================================
*/

const idVec3 &rvIconManager::GetTeamIconHeight( const idPlayer *player ) {
	if ( !teamIconHeightCached && player != NULL ) {
		teamIconHeight[ 0 ] = player->spawnArgs.GetVector( "team_icon_height_marine" );
		teamIconHeight[ 1 ] = player->spawnArgs.GetVector( "team_icon_height_strogg" );
		teamIconHeightCached = true;
	}
	return teamIconHeight[ ( player != NULL && player->team != 0 ) ? 1 : 0 ];
}

void rvIconManager::AddIcon( int clientNum, const char* iconName ) {
	idPlayer* player = gameLocal.GetLocalPlayer();
	if ( player == NULL || clientNum < 0 || clientNum >= MAX_CLIENTS ) {
		return;
	}

	icons[ clientNum ].Append( rvPair<rvIcon*, int>(new rvIcon(), gameLocal.time + ICON_STAY_TIME) );
	icons[ clientNum ][ icons[ clientNum ].Num() - 1 ].First()->CreateIcon( player->spawnArgs.GetString( iconName ), (clientNum == gameLocal.localClientNum ? gameLocal.localClientNum + 1 : 0) );
}

void rvIconManager::UpdateIcons( void ) {
	if( gameLocal.GetLocalPlayer() == NULL || !gameLocal.GetLocalPlayer()->GetRenderView() ) {
		return;
	}

	// draw team icons
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	if ( variant == jkx::gameVariant_t::JK2MP || variant == jkx::gameVariant_t::JK3MP ) {
		ArenaIcons( *gameLocal.GetLocalPlayer( ), teamIcons, chatIcons, variant == jkx::gameVariant_t::JK3MP );
	} else {
		if ( gameLocal.PlayersShareSide( ) ) {
			UpdateTeamIcons( );
		}
		UpdateChatIcons( );
	}

	// remove old icons and icons not in our snapshot
	// ** if you want to have permanent icons, you'll have to add support
	// ** for the icons to re-appear when the player comes back in your snapshot (like team icons and chat icons)
	for ( int i = 0; i < MAX_CLIENTS; i++ ) {
		for( int j = 0; j < icons[ i ].Num(); j++ ) {
			if( gameLocal.time > icons[ i ][ j ].Second() || (gameLocal.entities[ i ] && gameLocal.entities[ i ]->fl.networkStale) ) {
				rvIcon* oldIcon = icons[ i ][ j ].First();
				oldIcon->FreeIcon();
				icons[ i ].RemoveIndex( j-- );
				delete oldIcon;
			}
		}
	}

	idPlayer* localPlayer = gameLocal.GetLocalPlayer();

    // draw extra icons
	for ( int i = 0; i < MAX_CLIENTS; i++ ) {
		if( gameLocal.localClientNum == i ) {
			continue;
		}

		if( gameLocal.entities[ i ] && gameLocal.entities[ i ]->IsType( idPlayer::GetClassType() ) ) {
			idPlayer* player = static_cast<idPlayer*>(gameLocal.entities[ i ]);

			if( player->IsHidden() || !icons[ i ].Num() ) {
				continue;
			}

			// distribute the icons appropriately
			int maxHeight = 0;
			int totalWidth = 0;

			for( int j = 0; j < icons[ i ].Num(); j++ ) {
				if( icons[ i ][ j ].First()->GetHeight() > maxHeight ) {
					maxHeight = icons[ i ][ j ].First()->GetHeight();
				}
				totalWidth += icons[ i ][ j ].First()->GetWidth();
			}
			
			idVec3 centerIconPosition = GetTeamIconHeight( player );
			

			if( teamIcons[ player->entityNumber ].GetHandle() >= 0 ) {
				centerIconPosition[ 2 ] += teamIcons[ player->entityNumber ].GetHeight();
			}

			int incrementalWidth = 0;
			for( int j = 0; j < icons[ i ].Num(); j++ ) {
				idVec3 iconPosition = centerIconPosition;
				iconPosition += ( (-totalWidth / 2) + incrementalWidth + (icons[ i ][ j ].First()->GetWidth() / 2) ) * localPlayer->GetRenderView()->viewaxis[ 1 ];
				incrementalWidth += icons[ i ][ j ].First()->GetWidth();
				icons[ i ][ j ].First()->UpdateIcon( player->GetPhysics()->GetOrigin() + iconPosition, localPlayer->GetRenderView()->viewaxis );
			}
		}
	}
}

void rvIconManager::UpdateTeamIcons( void ) {
	idPlayer* localPlayer = gameLocal.GetLocalPlayer();
	if ( !localPlayer || !localPlayer->GetRenderView() ) {
		return;
	}
	const idMat3 &viewAxis = localPlayer->GetRenderView()->viewaxis;
	int localTeam = localPlayer->team;
	bool spectating = localPlayer->spectating;

	if( localPlayer->spectating ) { 
		idEntity* specEnt = ( localPlayer->spectator >= 0 && localPlayer->spectator < MAX_CLIENTS )
			? gameLocal.entities[ localPlayer->spectator ] : NULL;
		if( specEnt && specEnt->IsType( idPlayer::GetClassType() ) ) {
			idPlayer* spec = static_cast<idPlayer*>( specEnt );
			localTeam = spec->team;
			localPlayer = spec;
		} else {
			localTeam = -1;
		}
	}
	for ( int i = 0; i < MAX_CLIENTS; i++ ) {
		if( gameLocal.localClientNum == i ) {
			continue;
		}

		//if entity i is a player, manage his icon.
		if( gameLocal.entities[ i ] && gameLocal.entities[ i ]->IsType( idPlayer::GetClassType() ) && !gameLocal.entities[ i ]->fl.networkStale && !spectating ) {
			idPlayer* player = static_cast<idPlayer*>(gameLocal.entities[ i ]);
			
			//if the player is alive and not hidden, show his icon.
			if( player->team == localTeam && !player->IsHidden() && !player->pfl.dead && gameLocal.mpGame.IsInGame( i ) ) {
				if( teamIcons[ i ].GetHandle() < 0 ) {
					teamIcons[ i ].CreateIcon( player->spawnArgs.GetString( player->team ? "mtr_team_icon_strogg" : "mtr_team_icon_marine" ), (player == localPlayer ? localPlayer->entityNumber + 1 : 0) );
				}
				teamIcons[ i ].UpdateIcon( player->GetPhysics()->GetOrigin() + GetTeamIconHeight( player ), viewAxis );
			//else, the player is hidden, dead, or otherwise not needing an icon-- free it.
			} else {
				if( teamIcons[ i ].GetHandle() >= 0 ) {
					teamIcons[ i ].FreeIcon();
				}
			}
		//if entity i is not a player, free icon i from the map.
		} else if( teamIcons[ i ].GetHandle() >= 0 ) {
			teamIcons[ i ].FreeIcon();	
		}
	}
}

void rvIconManager::UpdateChatIcons( void ) {
	idPlayer *localPlayer = gameLocal.GetLocalPlayer();
	if ( localPlayer == NULL || localPlayer->GetRenderView() == NULL ) {
		return;
	}

	int localInst = localPlayer->GetInstance();
	for ( int i = 0; i < MAX_CLIENTS; i++ ) {
		if ( gameLocal.localClientNum == i ) {
			continue;
		}

		if ( gameLocal.entities[ i ] && gameLocal.entities[ i ]->IsType( idPlayer::GetClassType() ) && !gameLocal.entities[ i ]->fl.networkStale ) {
			idPlayer *player = static_cast< idPlayer* >( gameLocal.entities[ i ] );

			// openQ4: ask the player's own movement physics whether it is dead.
			// GetPhysics() is the ragdoll once a player dies, and reading it as
			// idPhysics_Player made IsDead() come out at random, so the bubble
			// blinked over the corpse of a bot still typing its death line.
			if ( player->isChatting &&
				!player->IsHidden() &&
				!static_cast< idPhysics_Player * >( player->GetPlayerPhysics() )->IsDead() &&
				gameLocal.mpGame.IsInGame( i ) 
				&& (localInst == player->GetInstance())) {
				if ( chatIcons[ i ].GetHandle() < 0 ) {
					chatIcons[ i ].CreateIcon( player->spawnArgs.GetString( "mtr_icon_chatting" ), ( player == gameLocal.GetLocalPlayer() ? player->entityNumber + 1 : 0) );
				}
				int maxHeight = 0;
				for ( int j = 0; j < icons[ i ].Num(); j++ ) {
					if ( icons[ i ][ j ].First()->GetHeight() > maxHeight ) {
						maxHeight = icons[ i ][ j ].First()->GetHeight();
					}
				}
				if ( teamIcons[ i ].GetHandle() >= 0 && teamIcons[ i ].GetHeight() > maxHeight ) {
					maxHeight = teamIcons[ i ].GetHeight();
				}
				idVec3 centerIconPosition = GetTeamIconHeight( player );
				centerIconPosition[ 2 ] += maxHeight;
				chatIcons[ i ].UpdateIcon( player->GetPhysics()->GetOrigin() + centerIconPosition, localPlayer->GetRenderView()->viewaxis );
			} else if ( chatIcons[ i ].GetHandle() >= 0 ) {
				chatIcons[ i ].FreeIcon();
			}
		} else if ( chatIcons[ i ].GetHandle() >= 0 ) {
			chatIcons[ i ].FreeIcon();
		}
	}
}

/*
===============
rvIconManager::Shutdown
===============
*/
void rvIconManager::Shutdown( void ) {
	int i, j;

	teamIconHeightCached = false;
	teamIconHeight[ 0 ].Zero();
	teamIconHeight[ 1 ].Zero();

	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		for ( j = 0; j < icons[ i ].Num(); j++ ) {
			rvIcon *icon = icons[ i ][ j ].First();
			if ( icon != NULL ) {
				icon->FreeIcon();
				delete icon;
			}
		}
		icons[ i ].Clear();
		teamIcons[ i ].FreeIcon();
		chatIcons[ i ].FreeIcon();
	}
}
