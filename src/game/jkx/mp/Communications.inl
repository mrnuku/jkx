// Copyright (C) 2026 JKX
#include "Communications.h"
#include "hud/ClassicHud.h"
#include "../../../framework/KeyInput.h"
#include "../jk2mp/Orders.inl"
#include "../jk3mp/hud/VoiceMenu.inl"

bool jkx::BotMenuActiveMP( ) {
	return ui_voiceMenu.GetBool( ) && botPicking;
}

bool jkx::SiegePanelActiveJK3MP( ) {
	return ui_voiceMenu.GetBool( ) && siegeDocument && ( siegePicking || siegeRound );
}

static void RegisterCommunicationsMP( ) {
	cmdSystem->AddCommand( "ui_quickBots", Cmd_QuickBotsMP, CMD_FL_GAME, "apply the host's blue and red bot slots" );
	cmdSystem->AddCommand( "ui_addbot", Cmd_BotMenu_f, CMD_FL_GAME,
						   "open the arena bot picker on the host [name or zero-based number]" );
	for ( int row = 1; row <= 8; ++row ) {
		for ( int side = 0; side < 2; ++side ) {
			const idStr key = va( side ? "ui_redteam%d" : "ui_blueteam%d", row );
			if ( !cvarSystem->Find( key ) ) {
				cvarSystem->SetCVarInteger( key, 1, CVAR_ARCHIVE );
			}
		}
	}
	const char *commands[] = { "nextOrder", "prevTeamMember", "nextTeamMember" };
	for ( const char *name : commands ) {
		cmdSystem->AddCommand( name, Cmd_OrderJK2MP, CMD_FL_GAME, "select an Outcast CTF team member or order" );
	}
	for ( const voiceAliasJK2MP_t &alias : voiceAliasesJK2MP ) {
		cmdSystem->AddCommand( alias.command, Cmd_VoiceAliasJK2MP, CMD_FL_GAME, "Outcast arena voice request" );
	}
	cmdSystem->AddCommand( "briefing", Cmd_SiegeBriefingJK3MP, CMD_FL_GAME, "show the current Siege team objectives" );
	cmdSystem->AddCommand( "ui_opensiegemenu", Cmd_OpenSiegeMenuJK3MP, CMD_FL_GAME,
						   "open the Academy Siege team and class menu" );
	cmdSystem->AddCommand( "voicechat", Cmd_VoiceChatJK3MP, CMD_FL_GAME, "open the Academy team voice menu" );
	cmdSystem->AddCommand( "voiceMenuInput", Cmd_VoiceInputJK3MP, CMD_FL_GAME, "route local menu input" );
}

void jkx::ResetCommunicationsMP( ) {
	CloseVoiceJK3MP( );
	botChoice		= { };
	siegeClassShown = false;
	currentOrder	= { };
}

void jkx::CancelCommunicationsMP( ) {
	CloseVoiceJK3MP( );
}

void jkx::UpdateTeamOrdersMP( ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( local && currentOrder.deadline && gameLocal.time > currentOrder.deadline &&
		 gameLocal.GameVariant( ) == gameVariant_t::JK2MP ) {
		CheckOrderPendingJK2MP( *local );
	}
}

void jkx::DrawCommunicationsMP( ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	// WP_InitForcePowers sends scl once on entry, even with a legal default
	// class. Let the native join offer finish first and honour automatic joins.
	if ( local && local->entityNumber >= 0 && local->entityNumber < MAX_CLIENTS && !local->wantSpectate &&
		 jkx::PromptSiegeClassJK3MP( siegeClassShown, cvarSystem->GetCVarBool( "ui_autoJoin" ),
									 cvarSystem->GetCVarBool( "ui_joined" ), ui_voiceMenu.GetBool( ) ) &&
		 jkxClassicHud::MultiplayerActive( ) && gameLocal.mpGame.IsInGame( local->entityNumber ) &&
		 SiegePageJK3MP( ) ) {
		OpenSiegePageJK3MP( );
	}
	if ( ui_voiceMenu.GetBool( ) && siegeRound ) {
		if ( ArenaMenuAvailableMP( ) && jkxClassicHud::MultiplayerActive( ) ) {
			DrawSiegeRoundJK3MP( );
		} else {
			CloseVoiceJK3MP( );
		}
	} else if ( BotMenuActiveMP( ) ) {
		DrawBotMenuMP( );
	} else if ( ui_voiceMenu.GetBool( ) && siegePicking ) {
		const idDict *page = SiegePageJK3MP( );
		if ( page ) {
			DrawSiegePageJK3MP( *page );
		} else {
			CloseVoiceJK3MP( );
		}
	} else if ( ui_voiceMenu.GetBool( ) ) {
		const idDict *menu = VoiceMenuJK3MP( );
		if ( menu ) {
			DrawVoiceMenuJK3MP( *menu );
		} else {
			CloseVoiceJK3MP( );
		}
	}
}
