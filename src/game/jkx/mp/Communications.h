// Copyright (C) 2026 JKX
#pragma once

#include "../hud/MenuRect.h"

namespace jkx {
void ResetCommunicationsMP( );
void CancelCommunicationsMP( );
void UpdateTeamOrdersMP( );
void DrawCommunicationsMP( );
bool BotMenuActiveMP( );
bool OpenSiegeRoundJK3MP( const char *message );
bool SiegePanelActiveJK3MP( );

constexpr bool VoiceOutsideJK3MP( int x, int y ) {
	return !MenuRect( x, y, 10, 100, 180, 260 );
}

constexpr bool PromptSiegeClassJK3MP( bool shown, bool automatic, bool joined, bool covered ) {
	return !shown && !automatic && joined && !covered;
}

constexpr int VoiceTitleJK3MP( int page ) {
	return page == 0 ? 0 : page == 1 ? 8 : page == 2 ? 12 : page == 3 ? 17 : page == 4 ? 24 : page == 5 ? 30 : 35;
}

constexpr int VoiceRowsJK3MP( int page ) {
	// UI_Chat_Spot_HandleKey checks a fifth button. ingame_voicechat.menu only defines four.
	return page == 1 ? 3 : page == 2 || page == 5 ? 4 : page == 4 ? 5 : 6;
}

constexpr int VoiceShortcutJK3MP( int page, int key ) {
	// UI_Chat_*_HandleKey accepts both digit and shifted US keys.
	for ( int i = 0; i < VoiceRowsJK3MP( page ); ++i ) {
		if ( key == '1' + i || key == "!@#$%^"[ i ] ) {
			return i;
		}
	}
	return -1;
}

constexpr int VoiceHitJK3MP( int page, int x, int y ) {
	if ( MenuRect( x, y, 20, 335, 160, 20 ) ) {
		return VoiceRowsJK3MP( page );
	}
	for ( int i = 0; i < VoiceRowsJK3MP( page ); ++i ) {
		if ( MenuRect( x, y, 20, 145 + 30 * i, 160, 20 ) ) {
			return i;
		}
	}
	return -1;
}

constexpr int NextOrderJK2MP( int task, bool enemyHasFlag, bool teamHasFlag ) {
	// Both flags can be home. In that case skip both contextual orders in one press.
	int next = task >= 0 && task < 7 ? task + 1 : 1;
	if ( next == 5 && !enemyHasFlag ) {
		++next;
	}
	if ( next == 6 && !teamHasFlag ) {
		++next;
	}
	return next;
}

constexpr bool OrderRosterJK2MP( bool teamGame, bool connected, bool spectator, bool hasTeam ) {
	return teamGame && connected && !spectator && hasTeam;
}

constexpr bool OrderRecipientJK2MP( int requested, int selected, int count, int current ) {
	// Only the slot immediately after the overlay means everyone. A
	// shrinking roster must not turn a stale selection into a broadcast.
	return requested == current && ( current >= 0 || selected == count );
}

constexpr int SelectMemberJK2MP( int slot, int count, bool forward ) {
	// Selection one past the list addresses everyone.
	return forward ? ( slot >= 0 && slot < count ? slot + 1 : 0 ) : ( slot > 0 && slot < count ? slot - 1 : count );
}
}
