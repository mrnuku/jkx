// Included beside the template command in SysCmds.cpp.
#include "ForceMenu.h"
#include "Pickup.h"
#include "../jk3mp/Siege.h"

static idCVar			ui_forceMenu( "ui_forceMenu", "0", CVAR_GAME | CVAR_BOOL | CVAR_ROM,
									  "Multiplayer Force editor owns local input" );
static jkx::forceMenu_t forceMenu;
#include "../jk3sp/weapon/SaberMenu.inl"
#include "../jk3mp/SaberMenu.inl"

const jkx::forceMenu_t *jkx::CurrentForceMenuMP( ) {
	return ui_forceMenu.GetBool( ) ? &forceMenu : NULL;
}

void jkx::CloseForceMenuMP( ) {
	if ( editingSabers || editingCampaignSabers ) {
		// Multiplayer returns through mpGame.Draw before the SP cleanup pass.
		jkxSaberPreview::Clear( );
		editingSabers = false;
		editingCampaignSabers = false;
	}
	ui_forceMenu.SetBool( false );
	if ( usercmdGen ) {
		usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, false );
	}
}

static void OpenForceMenuMP( const idPlayer &player ) {
	const idDict &server = gameLocal.serverInfo;
	const bool	  duel	 = gameLocal.gameType == GAME_DUEL || gameLocal.gameType == GAME_TOURNEY;
	const int	  mask	 = duel ? server.GetInt( "g_duelWeaponDisable", "1" ) : server.GetInt( "g_weaponDisable" );
	forceMenu			 = { };
	forceMenu.academy	 = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	forceMenu.teams		 = gameLocal.IsTeamGame( );
	if ( forceMenu.teams && server.GetBool( "g_forceBasedTeams" ) ) {
		forceMenu.teamForce = player.team == TEAM_MARINE ? 2 : player.team == TEAM_STROGG ? 1 : 0;
	}
	forceMenu.disabled	= server.GetInt( "g_forcePowerDisable" );
	forceMenu.freeSaber = jkx::HasSetSaberOnly( mask, forceMenu.academy );
	forceMenu.maxRank	= jkx::MasteryRankMP( server.GetInt( "g_maxForceRank", jkx::defaultMaxForceRankMP ) );
	forceMenu.rank		= forceMenu.maxRank;
	forceMenu.powers =
		jkx::LegalizedForcePowers( cvarSystem->GetCVarString( "forcepowers" ), forceMenu.rank, forceMenu.freeSaber,
								   forceMenu.teamForce, forceMenu.teams, forceMenu.disabled, forceMenu.academy );
	ui_forceMenu.SetBool( true );
	usercmdGen->InhibitUsercmd( INHIBIT_FORCE_MENU, true );
}

static void Cmd_ForceMenu_f( const idCmdArgs &args ) {
	// Session routes the active loadout editor's keys through this command.
	if ( editingSabers || editingCampaignSabers ) {
		Cmd_SaberMenu_f( args );
		return;
	}
	const idPlayer			*player	 = gameLocal.GetLocalPlayer( );
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	if ( !player || !usercmdGen || ( variant != jkx::gameVariant_t::JK2MP && variant != jkx::gameVariant_t::JK3MP ) ||
		 jkx::SiegeJK3MP( ) ) {
		return;
	}
	const char *action = args.Argv( 1 );
	const bool	open   = jkx::CurrentForceMenuMP( ) != NULL;
	if ( !open ) {
		if ( args.Argc( ) == 1 || !idStr::Icmp( action, "open" ) ) {
			OpenForceMenuMP( *player );
		}
		return;
	}
	const bool enter = !idStr::Icmp( action, "enter" );
	if ( args.Argc( ) == 1 || !idStr::Icmp( action, "cancel" ) ||
		 ( enter && forceMenu.selected == jkx::forceMenu_t::Cancel ) ) {
		jkx::CloseForceMenuMP( );
	} else if ( !idStr::Icmp( action, "commit" ) || ( enter && forceMenu.selected == jkx::forceMenu_t::Commit ) ) {
		char request[ 23 ];
		forceMenu.Request( request );
		cvarSystem->SetCVarString( "forcepowers", request );
		jkx::CloseForceMenuMP( );
	} else if ( !idStr::Icmp( action, "up" ) ) {
		forceMenu.Move( -1 );
	} else if ( !idStr::Icmp( action, "down" ) ) {
		forceMenu.Move( 1 );
	} else if ( !idStr::Icmp( action, "left" ) ) {
		forceMenu.Adjust( -1 );
	} else if ( enter || !idStr::Icmp( action, "right" ) ) {
		forceMenu.Adjust( 1 );
	}
}
