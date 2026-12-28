// Copyright (C) 2026 JKX
#include "Flags.h"

namespace jkx {
// The DB parameters carry a player slot (absent on automatic returns)
// and the flag colour. A carrier frag instead names the victim's team.
static void PrintCTFMessageMP( msg_evt_t event, int slot, int team ) {
	const bool		 academy = gameLocal.GameVariant( ) == gameVariant_t::JK3MP;
	const bool		 red	 = team == TEAM_MARINE;
	const char		*token	 = NULL;
	announcerSound_t voice	 = AS_NUM_SOUNDS;
	switch ( event ) {
		case MSG_FLAG_CARRIER_FRAGGED:
			token = "FRAGGED_FLAG_CARRIER";
			break;
		case MSG_FLAG_RETURNED:
		case MSG_FLAG_TIMEOUT:
		case MSG_FLAG_RECOVERED:
			if ( FlagReturnTextMP( academy, slot >= 0, event == MSG_FLAG_TIMEOUT ) ) {
				token = event == MSG_FLAG_RECOVERED ? "PLAYER_RETURNED_FLAG" : "FLAG_RETURNED";
			}
			voice = red ? AS_CTF_MARINE_FLAG_RETURNED : AS_CTF_STROGG_FLAG_RETURNED;
			break;
		case MSG_FLAG_TAKEN:
		case MSG_FLAG_TAKEN_SILENT:
			token = "PLAYER_GOT_FLAG";
			if ( event == MSG_FLAG_TAKEN ) {
				voice = red ? AS_CTF_STROGG_HAVE_FLAG : AS_CTF_MARINES_HAVE_FLAG;
			}
			break;
		case MSG_FLAG_CAPTURED:
		case MSG_FLAG_CAPTURED_LEAD:
		case MSG_FLAG_CAPTURED_TIE:
			token = "PLAYER_CAPTURED_FLAG";
			// A capture names the enemy flag. Everyone hears the scoring
			// side's cue, replaced by a tie or lead announcement.
			if ( event == MSG_FLAG_CAPTURED_TIE ) {
				voice = AS_TEAM_TEAMS_TIED;
			} else if ( event == MSG_FLAG_CAPTURED_LEAD ) {
				voice = red ? AS_TEAM_STROGG_LEAD : AS_TEAM_MARINES_LEAD;
			} else {
				voice = red ? AS_TEAM_STROGG_SCORE : AS_TEAM_MARINES_SCORE;
			}
			break;
		default:
			return;
	}
	if ( voice != AS_NUM_SOUNDS ) {
		gameLocal.mpGame.ScheduleAnnouncerSound( voice, gameLocal.time );
	}
	if ( !token ) {
		return;
	}
	const idDict *table = gameLocal.FindEntityDefDict( academy ? "jk3/hud/server" : "jk2/hud/server", false );
	if ( !table ) {
		return;
	}
	const char *key = table->GetString( va( "%s_%s", academy ? "mp_ingame" : "INGAMETEXT", token ) );
	if ( !*key ) {
		return;
	}
	idStr text = common->GetLocalizedString( key );
	text.Replace( "%s", common->GetLocalizedString( red ? "#str_981139" : "#str_981140" ) );
	if ( slot >= 0 ) {
		idStr name = gameLocal.userInfo[ slot ].GetString( "ui_name" );
		name.RemoveEscapes( S_ESCAPE_ICON | S_ESCAPE_COMMAND );
		gameLocal.Printf( "%s^7 %s\n", name.c_str( ), text.c_str( ) );
	} else {
		gameLocal.Printf( "%s\n", text.c_str( ) );
	}
}
}
