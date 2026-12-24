// ui/saber.menu edits a draft. Keep campaign style rewards out of the arena userinfo path.
#include "SaberMenu.h"
#include "../../sp/hud/MenuFocus.h"
static jkx::campaignSaberMenu_t campaignDraft;
static bool						editingCampaignSabers;

const jkx::campaignSaberMenu_t *jkx::CampaignSaberMenu( ) {
	return editingCampaignSabers ? &campaignDraft : NULL;
}

static void CampaignSaberCommand( idPlayer &player, const idCmdArgs &args ) {
	const char *action = args.Argv( 1 );
	if ( !editingCampaignSabers ) {
		if ( player.health <= 0 || player.spawnArgs.GetBool( "sab_removed" ) ||
			 player.GetGameTitle( ) != jkx::GAME_JK3 || jkx::CurrentForceMenuMP( ) ) {
			return;
		}
		int allow = player.spawnArgs.GetInt( "saber_menu" );
		if ( !idStr::Icmp( action, "testUpgrade" ) && gameLocal.CheatsOk( false ) ) {
			allow = 2;
		} else if ( args.Argc( ) > 1 && idStr::Icmp( action, "open" ) ) {
			return;
		}
		campaignDraft.Open( player, allow );
		editingCampaignSabers = true;
		ui_forceMenu.SetBool( true );
		usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, true );
		return;
	}
	const bool motion  = !idStr::Icmp( action, "move" );
	const bool reverse = !idStr::Icmp( action, "secondary" );
	const bool click   = reverse || !idStr::Icmp( action, "click" );
	if ( motion || click ) {
		if ( motion ) {
			campaignDraft.pointerX = idMath::ClampInt( 0, 639, campaignDraft.pointerX + atoi( args.Argv( 2 ) ) );
			campaignDraft.pointerY = idMath::ClampInt( 0, 479, campaignDraft.pointerY + atoi( args.Argv( 3 ) ) );
			campaignDraft.pointer  = true;
		}
		const int row = jkx::SaberFocusJK3( campaignDraft.pointerX, campaignDraft.pointerY, campaignDraft.upgrade,
											campaignDraft.type, campaignDraft.alternate );
		if ( row < 0 || !campaignDraft.pointer ) {
			return;
		}
		campaignDraft.row = row;
		if ( motion ) {
			return;
		}
	} else {
		campaignDraft.pointer = false;
	}
	const bool enter = click || !idStr::Icmp( action, "enter" );
	// saber.menu onESC updates the cvars before closing. Explicit cancel and
	// map shutdown still discard the draft.
	const bool escape = !idStr::Icmp( action, "escape" );
	const bool apply  = escape || !idStr::Icmp( action, "commit" ) || ( enter && campaignDraft.row == 6 );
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
		jkx::CloseForceMenuMP( );
	} else if ( !idStr::Icmp( action, "down" ) || !idStr::Icmp( action, "up" ) ) {
		const int step = !idStr::Icmp( action, "down" ) ? 1 : 6;
		int		 &row  = campaignDraft.row;
		do {
			row = ( row + step ) % 7;
		} while ( ( !row && campaignDraft.upgrade != 2 ) || ( ( row == 2 || row == 4 ) && campaignDraft.type != 1 ) ||
				  ( row == 5 && ( campaignDraft.type || !campaignDraft.alternate ) ) );
	} else if ( campaignDraft.row < 6 &&
				( enter || !idStr::Icmp( action, "left" ) || !idStr::Icmp( action, "right" ) ) ) {
		int step = reverse || !idStr::Icmp( action, "left" ) ? -1 : 1;
		if ( click && campaignDraft.row == 0 ) {
			step = ( campaignDraft.pointerY - 132 ) / 20 - campaignDraft.type;
		} else if ( click && ( campaignDraft.row == 3 || campaignDraft.row == 4 ) ) {
			step = ( campaignDraft.pointerX - 446 ) / 34 - campaignDraft.color[ campaignDraft.row - 3 ];
		}
		if ( !step ) {
			return;
		}
		campaignDraft.Cycle( step );
		const char *cue = !campaignDraft.row ? "choose_saber" : campaignDraft.row <= 2 ? "choose_hilt" : "choose_blade";
		player.StartSoundShader( declManager->FindSound( va( "jk3/saber_menu/%s", cue ) ), SND_CHANNEL_ITEM, 0, false,
								 NULL );
	}
}
