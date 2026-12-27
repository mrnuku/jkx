#pragma once

namespace jkx {
// SV_DirectConnect tests the first challenge round trip, not the time
// spent answering a password prompt or negotiating pure content.
constexpr const char *ArenaPingDenial( bool lan, int ping, int minimum, int maximum ) {
	return lan							   ? nullptr
		   : minimum > 0 && ping < minimum ? "#str_981998"
		   : maximum > 0 && ping > maximum ? "#str_981999"
										   : nullptr;
}

constexpr int ArenaReconnectMsec( bool academy, int seconds, int nativeFloor ) {
	return academy && seconds > 0 && seconds <= 9999 && seconds * 1000 > nativeFloor ? seconds * 1000 : nativeFloor;
}

// UI_ForceMaxRank_HandleKey accepts 1 through MAX_FORCE_RANK. Zero
// can be displayed on menu entry but is skipped when cycling.
constexpr int CycleArenaMastery( int rank, bool previous ) {
	return previous ? ( rank <= 1 ? 7 : rank - 1 ) : ( rank >= 7 ? 1 : rank + 1 );
}

// Both ui_main.c files use the same eighteen power bits. Outcast keeps
// the three saber skills when disabling powers. Academy's Limited duel
// setting also leaves Levitation, Push and Pull available.
constexpr int arenaForceAll		= ( 1 << 18 ) - 1;
constexpr int arenaForceNoSaber = ( 1 << 15 ) - 1;
constexpr int arenaForceLimited = arenaForceNoSaber & ~( ( 1 << 1 ) | ( 1 << 3 ) | ( 1 << 4 ) );

constexpr int ArenaForceChoice( int disabled ) {
	// setui_dualforcepower displays custom restrictions as No. Leave
	// the actual mask alone until the host operates the control.
	return !disabled ? 0 : disabled == arenaForceLimited ? 2 : 1;
}

constexpr int ArenaForceMask( bool academy, bool duel, int choice ) {
	return !choice ? 0 : !academy ? arenaForceNoSaber : duel && choice == 2 ? arenaForceLimited : arenaForceAll;
}

// UI_DrawTeamMember numbers the non-team rows in alternating team order.
// A closed slot keeps its draft when the host lowers the player limit.
constexpr int ArenaSlot( int row, bool blue, int limit ) {
	const int slot = row >= 1 && row <= 8 ? row * 2 - ( blue ? 1 : 0 ) : 0;
	return slot <= limit ? slot : 0;
}

constexpr int ArenaBotIndex( int value, int count ) {
	return value >= 2 && value - 2 < count ? value - 2 : -1;
}

// UI_TeamMember_HandleKey skips the old None position. The host can
// always get back to Human, including when a roster has been replaced.
constexpr int CycleArenaSlot( int value, int count, bool previous ) {
	if ( count < 1 ) {
		return 1;
	}
	if ( value < 1 || value - 1 > count ) {
		value = 1;
	}
	if ( previous ) {
		return value == 1 ? count + 1 : value - 1;
	}
	return value == count + 1 ? 1 : value + 1;
}
}
