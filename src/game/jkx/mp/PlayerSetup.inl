// Included beside the Force and saber editor commands.
#include "SetupLayout.h"

const jkx::playerSetupMP_t *jkx::CurrentPlayerSetupMP( ) {
	return playerSetup.page ? &playerSetup : NULL;
}

static int SetupGameTypeMP( const jkx::forceMenu_t &menu ) {
	if ( jkx::HolocronMP( ) ) {
		return 1;
	}
	if ( jkx::JediMasterMP( ) ) {
		return 2;
	}
	if ( menu.teams ) {
		return menu.academy ? 6 : 5;
	}
	return rvDuelGameState::PowerDuel( ) ? 4 : gameLocal.gameType == GAME_DUEL ? 3 : 0;
}

bool jkx::playerSetupMP_t::Visible( const forceMenu_t &menu, const idStr &item ) const {
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || item.IsEmpty( ) ) {
		return false;
	}
	const idStr group = page->GetString( item + "_group" );
	if ( !group.Icmp( "highlights" ) ) {
		const idStr over = Key( hover );
		if ( !over.Icmp( "applycurrent" ) ) {
			return !item.Icmp( "applyjoinButton" );
		}
		return !item.Icmp( over + "Button" ) ||
			   ( !over.Icmp( "configforcebutton" ) && !item.Icmp( "configforcebuttonback" ) );
	}
	if ( !page->GetBool( item + "_visible", "1" ) ) {
		return false;
	}
	const int type = 1 << SetupGameTypeMP( menu );
	const int show = page->GetInt( item + "_showcvar" );
	if ( ( show && !( show & type ) ) || ( page->GetInt( item + "_hidecvar" ) & type ) ) {
		return false;
	}
	const bool force = menu.jedi && !menu.AllocationDisabled( );
	if ( !group.Icmp( "yesforce" ) || !group.Icmp( "noforce" ) ) {
		return force == !group.Icmp( "yesforce" );
	}
	if ( !group.Icmp( "yessaber" ) || !group.Icmp( "nosaber" ) ) {
		const bool saber = menu.powers.level[ forceLoadout_t::SaberOffense ] > 0;
		if ( saber != !group.Icmp( "yessaber" ) ) {
			return false;
		}
		// The two Outcast UI_EFFECTS items have no cvarTest of their own.
		if ( !item.Icmp( "effectfield" ) || !item.Icmp( "effectfield2" ) ) {
			return menu.teams == !item.Icmp( "effectfield2" );
		}
	}
	const setupActionMP_t action = Action( item );
	if ( action == setupActionMP_t::ROLE || SetupTeamMP( action ) != teamRequestMP_t::COUNT ||
		 action == setupActionMP_t::APPLY ) {
		return SetupActionMP( action, menu, player->spectating, false );
	}
	return true;
}

bool jkx::playerSetupMP_t::Active( const forceMenu_t &menu, const idStr &item ) const {
	const setupActionMP_t action = Action( item );
	if ( action == setupActionMP_t::NONE || ( action == setupActionMP_t::HEAD && !heads.Num( ) ) ||
		 !Visible( menu, item ) ) {
		return false;
	}
	return SetupActionMP( action, menu, gameLocal.GetLocalPlayer( )->spectating,
						  jkx::HolocronMP( ) || jkx::JediMasterMP( ) );
}

static const char *SetupModelCvarMP( ) {
	return !forceMenu.academy && forceMenu.teams ? "team_model" : "model";
}

static void SetupHeadsMP( bool initial ) {
	// UI_GetHeadName counts only the currently selected skin set.
	const char *filter = playerSetup.skin == 1 ? "/red" : playerSetup.skin == 2 ? "/blue" : "/default";
	idStr		model  = cvarSystem->GetCVarString( SetupModelCvarMP( ) );
	if ( model.Find( '/' ) >= 0 ) {
		model.StripFilename( );
	}
	playerSetup.heads.Clear( );
	const int count = playerSetup.page->GetInt( "headcount" );
	for ( int i = 0; i < count; ++i ) {
		idStr head = playerSetup.page->GetString( va( "head%d", i ) );
		if ( head.Find( filter, false ) < 0 ) {
			continue;
		}
		head.StripFilename( );
		if ( initial && !head.Icmp( model ) ) {
			playerSetup.selected = playerSetup.heads.Num( );
		}
		playerSetup.heads.Append( i );
	}
	playerSetup.selected = idMath::ClampInt( 0, Max( 0, playerSetup.heads.Num( ) - 1 ), playerSetup.selected );
	const int capacity	 = forceMenu.academy ? 18 : 6;
	playerSetup.first	 = playerSetup.selected / capacity * capacity;
}

static void StepSetupMP( int step, bool sound ) {
	const int count = playerSetup.page->GetInt( "count" );
	for ( int i = 0; i < count; ++i ) {
		playerSetup.focus = ( playerSetup.focus + step + count ) % count;
		if ( playerSetup.Active( forceMenu, playerSetup.Key( playerSetup.focus ) ) ) {
			if ( sound ) {
				ArenaMenuSoundMP( "menuroam" );
			}
			return;
		}
	}
	playerSetup.focus = -1;
}

static bool OpenPlayerSetupMP( ) {
	const idDict *page =
		gameLocal.FindEntityDefDict( forceMenu.academy ? "jk3/hud/player_setup" : "jk2/hud/player_setup", false );
	if ( !page || page->GetInt( "count" ) <= 0 ) {
		return false;
	}
	playerSetup			   = { };
	playerSetup.page	   = page;
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( forceMenu.teams && player && !player->spectating ) {
		playerSetup.skin = player->team == TEAM_MARINE ? 1 : 2;
	} else if ( !forceMenu.teams ) {
		const char *model = cvarSystem->GetCVarString( SetupModelCvarMP( ) );
		playerSetup.skin  = strstr( model, "/red" ) ? 1 : strstr( model, "/blue" ) ? 2 : 0;
	}
	SetupHeadsMP( true );
	StepSetupMP( 1, false );
	int controls = 0;
	for ( int row = 0; row < page->GetInt( "count" ); ++row ) {
		if ( playerSetup.Active( forceMenu, playerSetup.Key( row ) ) ) {
			++controls;
		}
	}
	gameLocal.DPrintf( "Player setup %s open controls=%d focus=%s\n", forceMenu.academy ? "jk3" : "jk2", controls,
					   playerSetup.Key( playerSetup.focus ).c_str( ) );
	return true;
}

static bool SetupContainsMP( const idVec4 &r ) {
	return forceMenu.mouseX > r.x && forceMenu.mouseX < r.x + r.z && forceMenu.mouseY > r.y &&
		   forceMenu.mouseY < r.y + r.w;
}

static void PlayerSetupInputMP( const char *action, bool move, bool secondary ) {
	using control	   = jkx::setupActionMP_t;
	const idDict &page = *playerSetup.page;
	if ( !idStr::Icmp( action, "escape" ) || !idStr::Icmp( action, "cancel" ) || !*action ||
		 ( forceMenu.pointer && !move && !SetupContainsMP( page.GetVec4( "rect" ) ) ) ) {
		jkx::CloseForceMenuMP( );
		return;
	}
	if ( !idStr::Icmp( action, "commit" ) ) {
		ApplyForceMenuMP( true );
		return;
	}
	playerSetup.hover = -1;
	if ( forceMenu.pointer ) {
		for ( int i = 0; i < page.GetInt( "count" ); ++i ) {
			const idStr key = playerSetup.Key( i );
			if ( SetupContainsMP( playerSetup.Rect( key ) ) && playerSetup.Active( forceMenu, key ) ) {
				playerSetup.hover = i;
				if ( playerSetup.focus != i ) {
					playerSetup.focus = i;
					ArenaMenuSoundMP( "menuroam" );
				}
				break;
			}
		}
		if ( move || playerSetup.hover < 0 ) {
			return;
		}
	}
	const bool	  wheel = !idStr::Icmp( action, "wheelup" ) || !idStr::Icmp( action, "wheeldown" );
	const int	  step	= secondary || !idStr::Icmp( action, "left" ) || !idStr::Icmp( action, "wheelup" ) ? -1 : 1;
	const idStr	  item	= playerSetup.Key( playerSetup.focus );
	const control key	= playerSetup.Action( item );
	if ( !idStr::Icmp( action, "up" ) || !idStr::Icmp( action, "down" ) || !idStr::Icmp( action, "tab" ) ||
		 ( wheel && key != control::HEAD ) ) {
		StepSetupMP( !idStr::Icmp( action, "up" ) ? -1 : step, true );
		return;
	}
	const bool accept = forceMenu.pointer || !idStr::Icmp( action, "enter" );
	if ( !playerSetup.Active( forceMenu, item ) ||
		 ( !accept && !wheel && idStr::Icmp( action, "left" ) && idStr::Icmp( action, "right" ) ) ) {
		return;
	}
	const jkx::teamRequestMP_t request = jkx::SetupTeamMP( key );
	if ( key == control::APPLY || request != jkx::teamRequestMP_t::COUNT ) {
		if ( accept ) {
			ApplyForceMenuMP( true );
			idPlayer *local = gameLocal.GetLocalPlayer( );
			if ( request != jkx::teamRequestMP_t::COUNT && local && local->IsType( jkxMultiplayerPlayer::Type ) ) {
				static_cast<jkxMultiplayerPlayer *>( local )->TeamCommandMP( int( request ) );
			}
		}
		return;
	}
	if ( key == control::FORCE || key == control::SABER ) {
		if ( accept ) {
			ArenaMenuSoundMP( "button1" );
			ClosePlayerSetupMP( );
			if ( key == control::SABER ) {
				OpenSaberEditorMP( );
			} else {
				PublishForceMenuMP( );
				forceMenu.selected = jkx::forceLoadout_t::Levitation;
				if ( !forceMenu.Focusable( forceMenu.selected ) ) {
					forceMenu.Move( 1 );
				}
			}
		}
		return;
	}
	if ( key == control::SIDE || key == control::ROLE ) {
		forceMenu.selected = key == control::SIDE ? jkx::forceMenu_t::Side : jkx::forceMenu_t::Jedi;
		forceMenu.Adjust( step );
		forceMenu.presetCount = presetNames[ forceMenu.powers.side - 1 ].Num( );
		if ( key == control::ROLE ) {
			return;
		}
	} else if ( key == control::COLOR ) {
		cvarSystem->SetCVarInteger( "color1", jkx::SetupColorMP( cvarSystem->GetCVarInteger( "color1" ), step ) );
	} else if ( key == control::SKIN || key == control::HEAD ) {
		const int capacity = forceMenu.academy ? 18 : 6;
		if ( key == control::SKIN ) {
			playerSetup.skin = ( playerSetup.skin + step + 3 ) % 3;
			SetupHeadsMP( false );
		} else if ( forceMenu.pointer ) {
			const idVec4 rect = playerSetup.Rect( item );
			const int	 hit =
				jkx::SetupHeadHitMP( forceMenu.academy, int( forceMenu.mouseX - rect.x ),
									 int( forceMenu.mouseY - rect.y ), playerSetup.first, playerSetup.heads.Num( ) );
			if ( hit < 0 ) {
				return;
			}
			playerSetup.selected = hit;
		} else {
			const int count		 = playerSetup.heads.Num( );
			const int next		 = playerSetup.selected + step * ( wheel && forceMenu.academy ? 6 : 1 );
			playerSetup.selected = idMath::ClampInt( 0, count - 1, next );
			playerSetup.first	 = playerSetup.selected / capacity * capacity;
		}
		const char *model = playerSetup.Head( playerSetup.selected, false );
		if ( *model ) {
			cvarSystem->SetCVarString( SetupModelCvarMP( ), model );
		}
	}
	ArenaMenuSoundMP( "button1" );
}
