// Academy uses the same modal input owner as the arena Force editor.
// The two drafts are mutually exclusive. Escape and map shutdown discard both.
#include "SaberMenu.h"
#include "../weapon/SaberPreview.h"

static jkx::saberMenu_t saberDraft;
static bool				editingSabers;
static int				saberRow;
static bool				saberRejected;

const jkx::saberMenu_t *jkx::CurrentSaberMenuMP( int &row, bool &rejected ) {
	row		 = saberRow;
	rejected = saberRejected;
	return editingSabers ? &saberDraft : NULL;
}

static void Cmd_SaberMenu_f( const idCmdArgs &args ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player && usercmdGen && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP ) {
		CampaignSaberCommand( *player, args );
		return;
	}
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !LoadoutAvailableMP( ) ) {
		if ( editingSabers ) {
			jkx::CloseForceMenuMP( );
		}
		return;
	}
	const char *action = args.Argv( 1 );
	if ( !editingSabers ) {
		if ( !jkx::CurrentForceMenuMP( ) && ( args.Argc( ) == 1 || !idStr::Icmp( action, "open" ) ) ) {
			saberDraft.Open( );
			saberRow	  = 0;
			saberRejected = false;
			editingSabers = true;
			ui_forceMenu.SetBool( true );
			usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, true );
		}
		return;
	}
	const bool enter = !idStr::Icmp( action, "enter" );
	const bool apply = !idStr::Icmp( action, "commit" ) || ( enter && saberRow == 5 );
	if ( apply || args.Argc( ) == 1 || !idStr::Icmp( action, "cancel" ) ) {
		if ( apply && !saberDraft.Apply( ) ) {
			saberRejected = true;
			return;
		}
		gameLocal.DPrintf( "Saber menu %s %s %s %d %d\n", apply ? "apply" : "cancel",
						   cvarSystem->GetCVarString( "saber1" ), cvarSystem->GetCVarString( "saber2" ),
						   cvarSystem->GetCVarInteger( "color1" ), cvarSystem->GetCVarInteger( "color2" ) );
		jkx::CloseForceMenuMP( );
	} else if ( !idStr::Icmp( action, "up" ) || !idStr::Icmp( action, "down" ) ) {
		const int step = !idStr::Icmp( action, "up" ) ? 5 : 1;
		do {
			saberRow = ( saberRow + step ) % 6;
		} while ( saberDraft.Category( ) != 4 && ( saberRow == 2 || saberRow == 4 ) );
	} else if ( saberRow != 5 && ( enter || !idStr::Icmp( action, "left" ) || !idStr::Icmp( action, "right" ) ) ) {
		saberDraft.Cycle( saberRow, !idStr::Icmp( action, "left" ) ? -1 : 1 );
		saberRejected	= false;
		const char *cue = saberRow == 0 ? "choose_saber" : saberRow <= 2 ? "choose_hilt" : "choose_blade";
		player->StartSoundShader( declManager->FindSound( va( "jk3/saber_menu/%s", cue ) ), SND_CHANNEL_ITEM, 0, false,
								  NULL );
	}
}
