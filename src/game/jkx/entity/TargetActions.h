#pragma once

#include "../GameVariant.h"
#include "../sp/Inventory.h"

class idEntity;

namespace jkx {
void UseTargetPrint( idEntity *activator, const char *message, int flags, int instance );

// Campaign ICARUS and Academy arena scripts bind each sequence to the
// receiving entity. Network clients only see the resulting world state.
constexpr bool TargetScriptAuthority( gameVariant_t variant, bool client ) {
	return variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP ||
		   ( variant == gameVariant_t::JK3MP && !client );
}

enum class movementTarget_t {
	NONE,
	WORLD,
	ACTOR
};

constexpr movementTarget_t MovementTargetSP( bool gravity, int flags, bool actor ) {
	// Both releases left the global friction branch empty.
	if ( flags & 1 ) {
		return gravity ? movementTarget_t::WORLD : movementTarget_t::NONE;
	}
	return actor ? movementTarget_t::ACTOR : movementTarget_t::NONE;
}

constexpr float TargetFrictionSP( gameTitle_t title, float friction, bool use ) {
	// Outcast increases ground drag for careful movement. Academy dropped this modifier.
	return title == GAME_JK2 && use ? friction * 3.0f : friction;
}

// Use_Target_Give supplies a touch even for an item that has not been linked.
// SP permits hidden items, but a successful Touch_Item frees them. In MP
// pickedUp identifies a placeholder and EF_NODRAW also prevents the touch.
constexpr bool TargetGiveVisible( bool multiplayer, bool hidden, bool pickedUp ) {
	return !pickedUp && ( !multiplayer || !hidden );
}

// BG_CanItemBeGrabbed caps each inventory item from electrobinoculars
// through sentry separately. INV_GOODIE_KEY follows that range in both games.
// A key still attached to its carrier belongs to NPC_Touch, not Touch_Item.
constexpr bool CanTakeHoldableNPCSP( int count, bool goodie, bool carrier ) {
	return !carrier && ( goodie || HoldableRoomSP( count ) );
}

constexpr bool TargetGiveNPCSP( gameTitle_t title, int flags, bool playerTeam, bool droppedEligible, bool goal ) {
	if ( title == GAME_JK3 ) {
		// Academy's ITMSF_NOPLAYER tests a nonzero client number despite
		// its name. An eligible dropped weapon must be the NPC's goal.
		return !( flags & 2 ) && ( droppedEligible ? goal : ( flags & 4 ) != 0 );
	}
	return title == GAME_JK2 && !( flags & ( playerTeam ? 4 : 2 ) ) && ( droppedEligible || ( flags & 6 ) );
}

constexpr bool TargetGivePlayerSP( gameTitle_t title, int flags, bool use, int movementTime, bool held,
								   bool knockedDown ) {
	// Outcast ITMSF_MONSTER and Academy ITMSF_ALLOWNPC both reject the player.
	if ( movementTime > 0 || held || knockedDown || ( flags & 4 ) ) {
		return false;
	}
	return title != GAME_JK3 || !( flags & 128 ) || use;
}

enum class targetKill_t {
	UNKNOWN,
	FALL,
	SHOCK,
	TELEFRAG
};

constexpr targetKill_t TargetKill( bool multiplayer, int flags ) {
	if ( multiplayer ) {
		return targetKill_t::TELEFRAG;
	}
	if ( flags & 1 ) {
		return targetKill_t::FALL;
	}
	return flags & 2 ? targetKill_t::SHOCK : targetKill_t::UNKNOWN;
}

constexpr int TargetScore( int count ) {
	return count ? count : 1;
}

// Only Use_Target_Print switches to cps. ICARUS always sends cp,
// even when the first character is a single at sign.
constexpr bool TargetPrintPackage( gameVariant_t variant, const char *message ) {
	return variant == gameVariant_t::JK3MP && message[ 0 ] == '@' && message[ 1 ] != '@';
}

constexpr bool TargetPrintDue( gameVariant_t variant, int now, float wait, int &deadline ) {
	// Academy MP target_print uses milliseconds and rejects the deadline itself.
	if ( variant == gameVariant_t::JK3MP && wait != 0.0f ) {
		if ( deadline >= now ) {
			return false;
		}
		deadline = int( now + wait );
	}
	return true;
}

enum class printAudience_t {
	PRIVATE,
	TEAMS,
	ALL
};

constexpr printAudience_t PrintAudience( bool multiplayer, bool client, int flags ) {
	if ( !multiplayer || ( client && ( flags & 4 ) ) ) {
		return printAudience_t::PRIVATE;
	}
	return flags & 3 ? printAudience_t::TEAMS : printAudience_t::ALL;
}
enum class printTeam_t {
	NONE = 0,
	RED	 = 1,
	BLUE = 2
};

constexpr bool TeamCommandRecipientMP( int flags, printTeam_t team, bool connected, bool teamGame, bool observer ) {
	// G_TeamCommand uses the session team. Losing a life can temporarily
	// put a member into a spectator view without leaving that team.
	return connected && teamGame && !observer && ( flags & static_cast<int>( team ) ) != 0;
}
} // namespace jkx
