// Copyright (C) 2026 JKX
// Included beside the template command in SysCmds.cpp.
#include "ForceMenu.h"
#include "../jk3sp/Character.h"
#include "SetupLayout.h"
#include "../jk3/hud/CharacterPreview.h"
#include "hud/ClassicHud.h"
#include "hud/CenterPrint.h"
#include "ArenaSpecial.h"
#include "Pickup.h"
#include "../jk3mp/Siege.h"

static idCVar			ui_forceMenu( "ui_forceMenu", "0", CVAR_GAME | CVAR_BOOL | CVAR_ROM,
									  "Multiplayer Force editor owns local input" );
static jkx::forceMenu_t forceMenu;
static idUserInterface *allocationDocument;

idUserInterface *jkx::ForceAllocationDocumentMP( ) {
	if ( !allocationDocument && uiManager ) {
		allocationDocument = uiManager->FindGui( "guis/hud/force_allocation.rui", true, true );
	}
	return allocationDocument;
}

static jkx::playerSetupMP_t playerSetup;
static idCVar				ui_playerNameEdit( "ui_playerNameEdit", "0", CVAR_GAME | CVAR_ROM | CVAR_INTEGER,
											   "Classic name input: 0 closed, 1 keyboard, 2 keyboard and paste" );
static int					setupReturnFocusMP = -1;

static bool ArenaMenuAvailableMP( ) {
	return usercmdGen && gameLocal.GetLocalPlayer( ) && gameLocal.GetDemoState( ) != DEMO_PLAYING &&
		   !gameLocal.isRepeater && !gameLocal.mpGame.GetCurrentMenu( ) && !gameLocal.mpGame.RetainedMenuCovered( );
}

static bool LoadoutAvailableMP( ) {
	return ArenaMenuAvailableMP( ) && !jkx::SiegeJK3MP( ) && !cvarSystem->GetCVarBool( "ui_voiceMenu" );
}

static void ArenaMenuSoundMP( const char *cue ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( local && ( gameLocal.isMultiplayer || ( playerSetup.page && playerSetup.page->GetBool( "campaign" ) ) ) ) {
		const bool academy = !gameLocal.isMultiplayer || gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
		const idSoundShader *sound =
			declManager->FindSound( va( "sound/%s/interface/%s", academy ? "jk3" : "jk2", cue ), false );
		if ( sound ) {
			// Item_SetFocus plays a local UI sample. Input can arrive outside
			// a simulation frame, when entity sound starts are suppressed.
			soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, sound->GetName( ) );
		}
	}
}

#include "../jk3sp/weapon/SaberMenu.inl"
#include "../jk3mp/SaberMenu.inl"
#include "../jk3/weapon/SaberMenu.inl"

const jkx::forceMenu_t *jkx::CurrentForceMenuMP( ) {
	return ui_forceMenu.GetBool( ) ? &forceMenu : NULL;
}

static jkx::forceMenu_t *EditingForceMP( ) {
	return jkx::CurrentForceMenuMP( ) && !editingSabers && !editingCampaignSabers ? &forceMenu : NULL;
}

static void RunSetupModelScriptMP( const idDict &page, const idStr &event ) {
	for ( int i = 0; i < 2; ++i ) {
		const char *key	  = jkx::SetupModelRequestMP( forceMenu.academy, i != 0 );
		const char *value = page.GetString( event + ( i ? "_head" : "_model" ) );
		if ( key && *value ) {
			cvarSystem->SetCVarString( key, value );
		}
	}
}

static void ClosePlayerSetupMP( bool userClose ) {
	if ( playerSetup.page ) {
		// Both ingame_player pages run ui_SetName on close, before opening
		// any other editor. Teardown and an explicit discard have no script.
		if ( playerSetup.character.profile ) {
			jkx::ClearCharacterPreviewJK3( );
		} else if ( playerSetup.name.PublishOnClose( userClose ) ) {
			cvarSystem->SetCVarString( "ui_name", playerSetup.name.value );
		}
		if ( userClose && !playerSetup.character.profile ) {
			RunSetupModelScriptMP( *playerSetup.page, "onclose" );
		}
		gameLocal.DPrintf( "Player setup %s close\n", forceMenu.academy ? "jk3" : "jk2" );
		ui_playerNameEdit.SetInteger( 0 );
		if ( playerSetup.document ) {
			uiManager->DeAlloc( playerSetup.document );
		}
		playerSetup = { };
	}
}

void jkx::CloseForceMenuMP( ) {
	ui_playerNameEdit.SetInteger( 0 );
	if ( allocationDocument ) {
		uiManager->DeAlloc( allocationDocument );
		allocationDocument = NULL;
	}
	ClosePlayerSetupMP( false );
	if ( campaignDraft.document ) {
		uiManager->DeAlloc( campaignDraft.document );
		campaignDraft.document = NULL;
	}
	if ( saberDraft.document ) {
		uiManager->DeAlloc( saberDraft.document );
		saberDraft.document = NULL;
	}
	setupReturnFocusMP = -1;
	if ( editingSabers || editingCampaignSabers ) {
		// Multiplayer returns through mpGame.Draw before the SP cleanup pass.
		jkxSaberPreview::Clear( );
		editingSabers		  = false;
		editingCampaignSabers = false;
	}
	ui_forceMenu.SetBool( false );
	if ( usercmdGen ) {
		usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, false );
	}
}

// UI_UpdateClientForcePowers publishes the request both on entering
// ingame_playerforce and on leaving it. The server still validates it at
// spawn. Keep "none" and "same" local. Treating them as unknown team
// names would invoke auto-join and can forfeit a tournament round.
static void PublishForceMenuMP( ) {
	if ( forceMenu.AllocationDisabled( ) ) {
		return;
	}
	char request[ 23 ];
	forceMenu.Request( request );
	cvarSystem->SetCVarString( "forcepowers", request );
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player && forceMenu.NotifyOnApply( player->spectating ) ) {
		const char *message =
			jkxClassicMatchHud::LocalizedTokenMP( jkx::TokenSectionMP( forceMenu.academy, true ), "FORCEPOWERCHANGED" );
		if ( message ) {
			gameLocal.Printf( "^2%s\n", message );
		}
	}
	forceMenu.touched = false;
}

static void AdjustForceMenuMP( int step ) {
	const bool touched		= forceMenu.touched;
	const bool becomingMerc = forceMenu.selected == jkx::forceMenu_t::Jedi && forceMenu.chooseJedi && forceMenu.jedi;
	forceMenu.Adjust( step );
	if ( becomingMerc ) {
		// UI_JediNonJedi_HandleKey publishes the cleared powers using
		// the previous touch state, then marks this change for Apply.
		forceMenu.touched = touched;
		PublishForceMenuMP( );
		forceMenu.touched = true;
	}
	forceMenu.presetCount = presetNames[ forceMenu.powers.side - 1 ].Num( );
}

static void OpenForceMenuMP( int team, int rank, bool publish = true ) {
	ClosePlayerSetupMP( false );
	setupReturnFocusMP	 = -1;
	const idDict &server = gameLocal.serverInfo;
	const bool	  duel	 = gameLocal.gameType == GAME_DUEL || gameLocal.gameType == GAME_TOURNEY;
	const int	  mask	 = duel ? server.GetInt( "g_duelWeaponDisable", "1" ) : server.GetInt( "g_weaponDisable" );
	forceMenu			 = { };
	forceMenu.academy	 = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	ui_playerNameEdit.SetInteger( 0 );
	forceMenu.filename.Begin( cvarSystem->GetCVarString( "ui_SaveFCF" ), forceMenu.academy ? 12 : 18 );
	forceMenu.teams		 = gameLocal.IsTeamGame( );
	forceMenu.teamForce	 = jkx::forceMenu_t::TeamSide( forceMenu.teams && server.GetBool( "g_forceBasedTeams" ), team );
	forceMenu.disabled	 = server.GetInt( "g_forcePowerDisable" );
	forceMenu.freeSaber	 = jkx::HasSetSaberOnly( mask, forceMenu.academy );
	forceMenu.maxRank	 = rank;
	forceMenu.rank		 = forceMenu.maxRank;
	forceMenu.powers =
		jkx::LegalizedForcePowers( cvarSystem->GetCVarString( "forcepowers" ), forceMenu.rank, forceMenu.freeSaber,
								   forceMenu.teamForce, forceMenu.teams, forceMenu.disabled, forceMenu.academy );
	forceMenu.InitRole( server.GetBool( "g_jediVmerc" ), jkx::HolocronMP( ) || jkx::JediMasterMP( ) );
	ListPresetsMP( forceMenu );
	// Opening the parent Player page needs the draft's visibility rules
	// but must not publish a Force request before the user applies it.
	if ( publish ) {
		PublishForceMenuMP( );
	}
	if ( !forceMenu.Focusable( forceMenu.selected ) ) {
		forceMenu.Move( 1 );
	}
	ui_forceMenu.SetBool( true );
	usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, true );
}

void jkx::ApplyForceRankMP( bool prompt ) {
	const int		   rank	 = cvarSystem->GetCVarInteger( "ui_rankChange" );
	const int		   team	 = cvarSystem->GetCVarInteger( "ui_myteam" );
	const forceMenu_t *draft = EditingForceMP( );
	const int		   side =
		forceMenu_t::TeamSide( gameLocal.IsTeamGame( ) && gameLocal.serverInfo.GetBool( "g_forceBasedTeams" ), team );
	// UI_ReadLegalForce reloads the committed build when the server changes
	// its constraints. Keep an unrelated draft and the saber editor intact.
	if ( ( prompt || ( draft && ( draft->maxRank != rank || draft->teamForce != side ) ) ) && LoadoutAvailableMP( ) ) {
		OpenForceMenuMP( team, rank );
	}
}

static bool OpenPlayerSetupMP( );

static void ApplyForceMenuMP( bool button, bool openSetup = false ) {
	// Both arena menus publish the current powers on user dismissal.
	// Explicit Cancel and non-user teardown discard the draft instead.
	if ( button ) {
		ArenaMenuSoundMP( "button1" );
	}
	ClosePlayerSetupMP( true );
	PublishForceMenuMP( );
	if ( openSetup && OpenPlayerSetupMP( ) ) {
		return;
	}
	jkx::CloseForceMenuMP( );
}

static float ForceMenuUnitMP( ) {
	const float aspect = float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
						 ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
	return Min( 1.1f, aspect );
}

#include "PlayerSetup.inl"

static void Cmd_ForceMenu_f( const idCmdArgs &args ) {
	// Session routes the active loadout editor's keys through this command.
	if ( editingSabers || editingCampaignSabers ) {
		Cmd_SaberMenu_f( args );
		return;
	}
	const idPlayer			*player	 = gameLocal.GetLocalPlayer( );
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	if ( variant == jkx::gameVariant_t::JK3SP ) {
		if ( !player || !usercmdGen || !jkx::UsesAcademyCharacter( *player ) || gameLocal.inCinematic ||
			 gameLocal.GetCamera( ) || player->health <= 0 || player->objectiveSystemOpen ||
			 player->spawnArgs.GetInt( "selection_page" ) || player->spawnArgs.GetInt( "selection_reward" ) ) {
			return;
		}
		if ( !jkx::CurrentForceMenuMP( ) ) {
			if ( !idStr::Icmp( args.Argv( 1 ), "character" ) ) {
				forceMenu		  = { };
				forceMenu.academy = true;
				OpenCharacterJK3( player );
				if ( playerSetup.page ) {
					ui_forceMenu.SetBool( true );
					usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, true );
				}
			}
			return;
		}
		if ( !playerSetup.page || !playerSetup.page->GetBool( "campaign" ) ) {
			return;
		}
	} else if ( ( variant != jkx::gameVariant_t::JK2MP && variant != jkx::gameVariant_t::JK3MP ) ||
				!LoadoutAvailableMP( ) ) {
		if ( jkx::CurrentForceMenuMP( ) ) {
			jkx::CloseForceMenuMP( );
		}
		return;
	}
	const char *action = args.Argv( 1 );
	const bool	open   = jkx::CurrentForceMenuMP( ) != NULL;
	if ( !open ) {
		if ( args.Argc( ) == 1 || !idStr::Icmp( action, "open" ) ) {
			const int team = player->spectating			   ? 3
							 : player->team == TEAM_MARINE ? 1
							 : player->team == TEAM_STROGG ? 2
														   : 0;
			OpenForceMenuMP( team, jkx::MasteryRankMP(
									   gameLocal.serverInfo.GetInt( "g_maxForceRank", jkx::defaultMaxForceRankMP ) ) );
		}
		return;
	}
	if ( !idStr::Icmp( action, "backspace" ) ) {
		// Only Academy accepts Backspace in UI_ForcePowerRank_HandleKey.
		// The separate character setup page keeps its previous-key binding.
		if ( !playerSetup.page && !forceMenu.BackspaceRank( ) ) {
			return;
		}
		action = "left";
	}
	if ( !idStr::Icmp( action, "release" ) ) {
		playerSetup.dragging = false;
		forceMenu.draggingPreset = false;
		return;
	}
	// Scroll the list without applying whichever template passes under
	// the pointer. The draft changes only on explicit selection.
	if ( !playerSetup.page && !forceMenu.filename.editing && forceMenu.pointer &&
		 ( !idStr::Icmp( action, "wheelup" ) || !idStr::Icmp( action, "wheeldown" ) ) &&
		 forceMenu.Hit( ForceMenuUnitMP( ) ) == jkx::forceMenu_t::Preset ) {
		forceMenu.ScrollPresets( !idStr::Icmp( action, "wheelup" ) ? -1 : 1 );
		return;
	}
	const bool move		 = !idStr::Icmp( action, "move" );
	const bool click	 = !idStr::Icmp( action, "click" );
	const bool secondary = !idStr::Icmp( action, "secondary" );
	forceMenu.pointer	 = move || click || secondary;
	if ( forceMenu.pointer ) {
		if ( move ) {
			forceMenu.mouseX = jkx::MenuCursor( forceMenu.mouseX, atoi( args.Argv( 2 ) ), 640 );
			forceMenu.mouseY = jkx::MenuCursor( forceMenu.mouseY, atoi( args.Argv( 3 ) ), 480 );
		}
	}
	if ( playerSetup.page ) {
		if ( !EditSetupNameMP( action, atoi( args.Argv( 2 ) ), move ) ) {
			PlayerSetupInputMP( action, move, secondary );
		}
		return;
	}
	if ( forceMenu.filename.editing ) {
		const bool consumed = EditSetupNameMP( action, atoi( args.Argv( 2 ) ), move );
		if ( forceMenu.filename.changed ) {
			forceMenu.saveFailed = false;
			cvarSystem->SetCVarString( "ui_SaveFCF", forceMenu.filename.value );
			forceMenu.filename.changed = false;
		}
		if ( consumed ) {
			return;
		}
	}
	if ( forceMenu.pointer ) {
		const float unit = ForceMenuUnitMP( );
		if ( forceMenu.draggingPreset || ( !move && forceMenu.PresetBar( unit ) ) ) {
			const jkx::setupScrollMP_t scroll = { false, forceMenu.presetCount + 1, 110, forceMenu.PresetStart( ), 17 };
			const int				   position = forceMenu.mouseY - 170;
			if ( forceMenu.draggingPreset ) {
				forceMenu.presetOffset = scroll.Drag( position );
			} else if ( position >= scroll.Thumb( ) && position < scroll.Thumb( ) + 16 ) {
				forceMenu.draggingPreset = true;
			} else {
				forceMenu.ScrollPresets( scroll.Step( position ) );
			}
			return;
		}
		if ( !move && forceMenu.Outside( unit ) ) {
			ApplyForceMenuMP( false );
			return;
		}
		const int row = forceMenu.Hit( unit );
		if ( row < 0 ) {
			return;
		}
		if ( forceMenu.selected != row ) {
			forceMenu.selected = row;
			ArenaMenuSoundMP( "menuroam" );
		}
		if ( move ) {
			return;
		}
	}
	if ( !forceMenu.pointer && forceMenu.selected == jkx::forceMenu_t::Preset &&
		 forceMenu.Focusable( forceMenu.selected ) ) {
		// Home and End only scroll. Paging also runs the template feeder.
		if ( !idStr::Icmp( action, "home" ) || !idStr::Icmp( action, "end" ) ) {
			forceMenu.presetOffset = !idStr::Icmp( action, "home" ) ? 0 : forceMenu.presetCount;
			forceMenu.presetOffset = forceMenu.PresetStart( );
			return;
		}
		if ( !idStr::Icmp( action, "pgup" ) || !idStr::Icmp( action, "pgdn" ) ) {
			const int first = forceMenu.PresetStart( );
			SelectTemplateMP( forceMenu, forceMenu.PagePreset( !idStr::Icmp( action, "pgup" ) ? -1 : 1 ) );
			forceMenu.RevealPreset( first );
			return;
		}
	}
	const bool enter = click || !idStr::Icmp( action, "enter" ) ||
					   ( secondary && ( forceMenu.selected == jkx::forceMenu_t::Commit ||
										forceMenu.selected == jkx::forceMenu_t::Cancel ) );
	if ( enter && forceMenu.selected == jkx::forceMenu_t::Filename ) {
		forceMenu.filename.StartEdit( forceMenu.academy );
		ui_playerNameEdit.SetInteger( forceMenu.academy ? 2 : 1 );
		return;
	}
	if ( enter && forceMenu.selected == jkx::forceMenu_t::SaveTemplate ) {
		char request[ 23 ];
		forceMenu.Request( request );
		forceMenu.saveFailed = !SaveTemplateMP( forceMenu.academy, &forceMenu, forceMenu.filename.value, request );
		ArenaMenuSoundMP( "button1" );
		return;
	}
	if ( !idStr::Icmp( action, "escape" ) ) {
		ApplyForceMenuMP( false );
	} else if ( args.Argc( ) == 1 || !idStr::Icmp( action, "cancel" ) ||
				( enter && forceMenu.selected == jkx::forceMenu_t::Cancel ) ) {
		jkx::CloseForceMenuMP( );
	} else if ( !idStr::Icmp( action, "commit" ) || ( enter && forceMenu.selected == jkx::forceMenu_t::Commit ) ) {
		ApplyForceMenuMP( true, enter );
	} else if ( !idStr::Icmp( action, "up" ) || !idStr::Icmp( action, "wheelup" ) ) {
		forceMenu.Move( -1 );
		ArenaMenuSoundMP( "menuroam" );
	} else if ( !idStr::Icmp( action, "down" ) || !idStr::Icmp( action, "tab" ) ||
				!idStr::Icmp( action, "wheeldown" ) ) {
		forceMenu.Move( 1 );
		ArenaMenuSoundMP( "menuroam" );
	} else if ( secondary || enter || !idStr::Icmp( action, "left" ) || !idStr::Icmp( action, "right" ) ) {
		const int direction = secondary || !idStr::Icmp( action, "left" ) ? -1 : 1;
		if ( forceMenu.ActionSound( ) ) {
			ArenaMenuSoundMP( "button1" );
		}
		if ( forceMenu.selected == jkx::forceMenu_t::Preset ) {
			SelectTemplateMP( forceMenu,
							  forceMenu.pointer ? forceMenu.PresetAtPointer( ) : forceMenu.NextPreset( direction ) );
		} else {
			AdjustForceMenuMP( direction );
		}
	}
}
