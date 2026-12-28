// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ui/jk2mp and ui/jamp gameinfo.txt enumerate different subsets. Keep the
// retail feeder selection separate from Q4's game type and wire numbers.
enum class hostMode_t {
	Automatic,
	Free,
	Holocron,
	Master,
	Duel,
	PowerDuel,
	Team,
	Siege,
	Capture,
	Ysalamiri
};

constexpr hostMode_t NextHostMode( hostMode_t current, bool academy, bool solo, bool backward ) {
	const hostMode_t  jo[]	= { hostMode_t::Free, hostMode_t::Holocron, hostMode_t::Master,	  hostMode_t::Duel,
								hostMode_t::Team, hostMode_t::Capture,	hostMode_t::Ysalamiri };
	const hostMode_t  ja[]	= { hostMode_t::Free, hostMode_t::Duel,	 hostMode_t::PowerDuel,
								hostMode_t::Team, hostMode_t::Siege, hostMode_t::Capture };
	const hostMode_t *modes = academy ? ja : jo;
	const int		  count = academy ? sizeof( ja ) / sizeof( ja[ 0 ] ) : sizeof( jo ) / sizeof( jo[ 0 ] );
	for ( int i = 0; i < count; ++i ) {
		if ( modes[ i ] == current ) {
			const int step = backward ? count - 1 : 1;
			const int next = ( i + step ) % count;
			// UI_NetGameType_HandleKey excludes Siege in both directions in Solo.
			return solo && modes[ next ] == hostMode_t::Siege ? modes[ ( next + step ) % count ] : modes[ next ];
		}
	}
	return hostMode_t::Free;
}

constexpr int HostGameType( hostMode_t mode ) {
	switch ( mode ) {
		case hostMode_t::Duel:
		case hostMode_t::PowerDuel:
			return 6;
		case hostMode_t::Siege:
		case hostMode_t::Team:
			return 2;
		case hostMode_t::Capture:
		case hostMode_t::Ysalamiri:
			return 3;
		default:
			return 0;
	}
}

constexpr int HostModeLabel( bool academy, hostMode_t mode ) {
	const int jo[] = { 0, 3, 4, 5, 6, 0, 7, 0, 9, 10 };
	const int ja[] = { 0, 3, 0, 0, 6, 7, 8, 9, 10, 0 };
	const int i	   = static_cast<int>( mode );
	if ( i < 1 || i > static_cast<int>( hostMode_t::Ysalamiri ) ) {
		return 0;
	}
	return academy ? 91209600 + ja[ i ] : 90069600 + jo[ i ];
}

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
