// Copyright (C) 2026 JKX
// ui/saber.menu edits a draft. Keep campaign style rewards out of the arena userinfo path.
#include "SaberMenu.h"
#include "SaberReward.h"
#include "../script/Campaign.h"
#include "../../sp/hud/MenuFocus.h"
#include "../../sp/hud/MenuSound.h"
static jkx::campaignSaberMenu_t campaignDraft;
static bool						editingCampaignSabers;

const jkx::campaignSaberMenu_t *jkx::CampaignSaberMenu( ) {
	return editingCampaignSabers ? &campaignDraft : NULL;
}

void jkx::OpenSaberRewardJK3SP( idPlayer &player, int story ) {
	if ( !usercmdGen || ( story != 7 && story != 13 ) || ( editingCampaignSabers && campaignDraft.story == story ) ) {
		return;
	}
	if ( CurrentForceMenuMP( ) ) {
		CloseForceMenuMP( );
	}
	campaignDraft.Open( player, story == 7 ? 1 : 2 );
	// The draft is transient, but a mandatory page can be saved while
	// browsing. Never restore focus to a control hidden by a type change.
	const int row	 = player.spawnArgs.GetInt( "selection_focus", "-1" );
	const int option = player.spawnArgs.GetInt( "selection_option", "-1" );
	if ( row >= ( story == 7 ? 5 : 0 ) && row <= 6 && option >= 0 &&
		 ( story == 7 ? option == 0 : option < SaberOptionsJK3( row, campaignDraft.upgrade, campaignDraft.type ) ) ) {
		campaignDraft.row	 = row;
		campaignDraft.option = option;
	}
	editingCampaignSabers = true;
	ui_forceMenu.SetBool( true );
	usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, true );
}

static void SaveRewardFocus( idPlayer &player ) {
	if ( campaignDraft.story && campaignDraft.option >= 0 ) {
		player.spawnArgs.SetInt( "selection_focus", campaignDraft.row );
		player.spawnArgs.SetInt( "selection_option", campaignDraft.option );
	}
}

static void CampaignSaberCommand( idPlayer &player, const idCmdArgs &args ) {
	const char *action = args.Argv( 1 );
	if ( !idStr::Icmp( action, "release" ) ) {
		return;
	}
	if ( !editingCampaignSabers ) {
		if ( player.health <= 0 || player.spawnArgs.GetBool( "sab_removed" ) || player.objectiveSystemOpen ||
			 player.spawnArgs.GetInt( "selection_page" ) || player.spawnArgs.GetInt( "selection_reward" ) ||
			 player.GetGameTitle( ) != jkx::GAME_JK3 || jkx::CurrentForceMenuMP( ) ) {
			return;
		}
		const bool create = !idStr::Icmp( action, "create" );
		int allow = player.spawnArgs.GetInt( "saber_menu" );
		if ( !idStr::Icmp( action, "testUpgrade" ) && gameLocal.CheatsOk( false ) ) {
			allow = 2;
		} else if ( !create && args.Argc( ) > 1 && idStr::Icmp( action, "open" ) ) {
			return;
		}
		campaignDraft.Open( player, allow, create );
		editingCampaignSabers = true;
		ui_forceMenu.SetBool( true );
		usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, true );
		return;
	}
	const bool styleOnly = campaignDraft.story == 7;
	const bool motion	 = !idStr::Icmp( action, "move" );
	const bool wheelDown = !idStr::Icmp( action, "wheeldown" );
	const bool wheel	 = wheelDown || !idStr::Icmp( action, "wheelup" );
	const bool reverse	 = !idStr::Icmp( action, "secondary" ) || wheelDown;
	const bool click	 = wheel || reverse || !idStr::Icmp( action, "click" );
	if ( motion || click ) {
		if ( motion ) {
			campaignDraft.pointerX = jkx::MenuCursor( campaignDraft.pointerX, atoi( args.Argv( 2 ) ), 640 );
			campaignDraft.pointerY = jkx::MenuCursor( campaignDraft.pointerY, atoi( args.Argv( 3 ) ), 480 );
			campaignDraft.pointer  = true;
		}
		const int row = styleOnly
							? jkx::StyleFocusJK3SP( campaignDraft.pointerX, campaignDraft.pointerY )
							: jkx::SaberFocusJK3( campaignDraft.pointerX, campaignDraft.pointerY, campaignDraft.upgrade,
												  campaignDraft.type, campaignDraft.creation );
		if ( !campaignDraft.pointer ) {
			return;
		}
		if ( row < 0 ) {
			campaignDraft.option = -1;
			return;
		}
		const int option = jkx::SaberButtonJK3( row, campaignDraft.pointerX, campaignDraft.pointerY );
		if ( motion && ( row != campaignDraft.row || option != campaignDraft.option ) ) {
			jkx::MenuFocusSoundSP( player, true );
		}
		campaignDraft.row	 = row;
		campaignDraft.option = option;
		SaveRewardFocus( player );
		// OpenJK extends Item_Multi_HandleKey to scroll the hovered control.
		// Scrolling over Continue or an icon must never commit a selection.
		if ( motion || ( wheel && !jkx::SaberWheelJK3( row ) ) ) {
			return;
		}
	} else {
		campaignDraft.pointer = false;
	}
	const bool up	= !idStr::Icmp( action, "up" );
	const bool down = !idStr::Icmp( action, "down" );
	const bool tab	= !idStr::Icmp( action, "tab" );
	if ( styleOnly && ( tab || up || down ) ) {
		jkx::MenuFocusSoundSP( player, true );
		campaignDraft.row	 = campaignDraft.row == 5 ? 6 : 5;
		campaignDraft.option = 0;
		SaveRewardFocus( player );
		return;
	}
	// Menu_HandleKey walks each authored button on Up/Down. Keep the
	// explicit saberMenu console commands for direct row navigation.
	if ( tab || ( ( up || down ) && !idStr::Icmp( args.Argv( 0 ), "forceMenu" ) ) ) {
		jkx::MenuFocusSoundSP( player, true );
		campaignDraft.option = jkx::SaberTabJK3( campaignDraft.row, campaignDraft.option, campaignDraft.upgrade,
												 campaignDraft.type, up, campaignDraft.creation );
		SaveRewardFocus( player );
		return;
	}
	const bool enter = click || !idStr::Icmp( action, "enter" );
	if ( enter && campaignDraft.option < 0 ) {
		return;
	}
	// saber.menu onESC updates the cvars before closing. Explicit cancel and
	// map shutdown still discard the draft.
	const bool escape = !idStr::Icmp( action, "escape" );
	// ui/saber.menu Back reopens characterMenu without updatesabercvars.
	// Escape does run that script before closesabermenu returns to creation.
	const bool back = campaignDraft.creation && ( escape || ( enter && campaignDraft.row == 7 ) );
	if ( back || ( campaignDraft.story && escape ) ) {
		if ( escape && !styleOnly ) {
			campaignDraft.SavePreferences( );
		}
		const idSoundShader *sound = declManager->FindSound( "sound/jk3/interface/esc", false );
		if ( sound ) {
			player.StartSoundShader( sound, SND_CHANNEL_ITEM, 0, false, NULL );
		}
		if ( back ) {
			jkx::CloseForceMenuMP( );
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, "forceMenu character" );
		}
		return;
	}
	// Reward choices remain mandatory and Escape never learns a style.
	if ( campaignDraft.story && ( args.Argc( ) == 1 || !idStr::Icmp( action, "cancel" ) ) ) {
		return;
	}
	const bool apply = escape || !idStr::Icmp( action, "commit" ) || ( enter && campaignDraft.row == 6 );
	if ( apply || args.Argc( ) == 1 || !idStr::Icmp( action, "cancel" ) ) {
		if ( apply && !campaignDraft.Apply( player ) ) {
			campaignDraft.rejected = true;
			return;
		}
		gameLocal.DPrintf( "Campaign saber %s [%s] [%s] %s\n", apply ? "apply" : "cancel",
						   player.spawnArgs.GetString( "sab_primary" ), player.spawnArgs.GetString( "sab_secondary" ),
						   player.spawnArgs.GetString( "sab_color1_1" ) );
		if ( apply ) {
			const idSoundShader *sound =
				declManager->FindSound( escape ? "sound/jk3/interface/esc" : "sound/jk3/interface/button1", false );
			if ( sound ) {
				player.StartSoundShader( sound, SND_CHANNEL_ITEM, 0, false, NULL );
			}
		}
		const bool reward = campaignDraft.story != 0;
		jkx::CloseForceMenuMP( );
		if ( reward ) {
			jkxCampaign::ContinueSaber( player );
		}
	} else if ( up || down ) {
		jkx::MenuFocusSoundSP( player, true );
		int &row = campaignDraft.row;
		row		 = jkx::SaberNextRowJK3( row, campaignDraft.upgrade, campaignDraft.type, up, campaignDraft.creation );
		campaignDraft.option = !row ? campaignDraft.type : row == 3 || row == 4 ? campaignDraft.color[ row - 3 ] : 0;
		SaveRewardFocus( player );
	} else if ( campaignDraft.row < 6 &&
				( enter || !idStr::Icmp( action, "left" ) || !idStr::Icmp( action, "right" ) ) ) {
		int		  step = reverse || !idStr::Icmp( action, "left" ) ? -1 : 1;
		const int row  = campaignDraft.row;
		if ( enter && row == 0 ) {
			// Each type action resets both hilt lists even on reselection.
			step = campaignDraft.option - campaignDraft.type;
		} else if ( enter && ( row == 3 || row == 4 ) ) {
			step = campaignDraft.option - campaignDraft.color[ row - 3 ];
		}
		campaignDraft.Cycle( step );
		if ( campaignDraft.story ) {
			campaignDraft.SaveChoices( player );
		}
		campaignDraft.option = !row ? campaignDraft.type : row == 3 || row == 4 ? campaignDraft.color[ row - 3 ] : 0;
		SaveRewardFocus( player );
		const char *cue = !campaignDraft.row ? "choose_saber" : campaignDraft.row <= 2 ? "choose_hilt" : "choose_blade";
		player.StartSoundShader(
			declManager->FindSound( styleOnly ? "sound/jk3/interface/button1" : va( "jk3/saber_menu/%s", cue ) ),
			SND_CHANNEL_ITEM, 0, false, NULL );
	}
}
