#include "Communications.h"
#include "hud/ClassicHud.h"
#include "../../../framework/KeyInput.h"
#include "../jk2mp/Orders.inl"
#include "../jk3mp/hud/VoiceMenu.inl"

static void RegisterCommunicationsMP( ) {
	const char *commands[] = { "nextOrder", "prevTeamMember", "nextTeamMember" };
	for ( const char *name : commands ) {
		cmdSystem->AddCommand( name, Cmd_OrderJK2MP, CMD_FL_GAME, "select an Outcast CTF team member or order" );
	}
	for ( const voiceAliasJK2MP_t &alias : voiceAliasesJK2MP ) {
		cmdSystem->AddCommand( alias.command, Cmd_VoiceAliasJK2MP, CMD_FL_GAME, "Outcast arena voice request" );
	}
	cmdSystem->AddCommand( "ui_opensiegemenu", Cmd_OpenSiegeMenuJK3MP, CMD_FL_GAME,
						   "open the Academy Siege team and class menu" );
	cmdSystem->AddCommand( "voicechat", Cmd_VoiceChatJK3MP, CMD_FL_GAME, "open the Academy team voice menu" );
	cmdSystem->AddCommand( "voiceMenuInput", Cmd_VoiceInputJK3MP, CMD_FL_GAME, "route local menu input" );
}

void jkx::ResetCommunicationsMP( ) {
	CloseVoiceJK3MP( );
	currentOrder = { };
}

void jkx::DrawCommunicationsMP( ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( local && currentOrder.deadline && gameLocal.time > currentOrder.deadline &&
		 gameLocal.GameVariant( ) == gameVariant_t::JK2MP ) {
		CheckOrderPendingJK2MP( *local );
	}
	if ( ui_voiceMenu.GetBool( ) && siegePicking ) {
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
