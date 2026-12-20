#pragma once

#include "../GameVariant.h"

namespace jkx {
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
} // namespace jkx
