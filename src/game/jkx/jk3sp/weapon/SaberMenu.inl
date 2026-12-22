// ui/saber.menu edits a draft. Keep campaign style rewards out of the arena userinfo path.
#include "SaberMenu.h"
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
	const bool enter = !idStr::Icmp( action, "enter" );
	const bool apply = !idStr::Icmp( action, "commit" ) || ( enter && campaignDraft.row == 6 );
	if ( apply || args.Argc( ) == 1 || !idStr::Icmp( action, "cancel" ) ) {
		if ( apply && !campaignDraft.Apply( player ) ) {
			campaignDraft.rejected = true;
			return;
		}
		gameLocal.DPrintf( "Campaign saber %s [%s] [%s] %s\n", apply ? "apply" : "cancel",
						   player.spawnArgs.GetString( "sab_primary" ), player.spawnArgs.GetString( "sab_secondary" ),
						   player.spawnArgs.GetString( "sab_color1_1" ) );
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
		campaignDraft.Cycle( !idStr::Icmp( action, "left" ) ? -1 : 1 );
		const char *cue = !campaignDraft.row ? "choose_saber" : campaignDraft.row <= 2 ? "choose_hilt" : "choose_blade";
		player.StartSoundShader( declManager->FindSound( va( "jk3/saber_menu/%s", cue ) ), SND_CHANNEL_ITEM, 0, false,
								 NULL );
	}
}
