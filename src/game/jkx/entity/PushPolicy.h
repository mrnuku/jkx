// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

enum class pushAim_t {
	Arc,
	Direction,
	Relative,
	Constant
};

constexpr pushAim_t PushAim( gameTitle_t title, bool multiplayer, bool brush, int flags ) {
	if ( multiplayer && title == GAME_JK2 ) {
		return pushAim_t::Arc;
	}
	if ( !brush ) {
		return flags & 2 ? pushAim_t::Constant : pushAim_t::Arc;
	}
	return flags & 16 ? pushAim_t::Relative : flags & 4 ? pushAim_t::Direction : pushAim_t::Arc;
}

constexpr float PushSpeed( bool brush, int flags, float speed ) {
	// SP_trigger_push overwrites even an explicit LINEAR speed. A relative
	// push without speed instead uses the distance to the destination.
	return ( brush ? ( flags & 4 ) != 0 : !speed ) ? 1000.0f : speed;
}

constexpr bool PushReady( int flags, int now, int previous, float wait ) {
	// MULTIPLE shares the open frame. Once it passes, the same wait applies.
	return now >= previous + wait || ( ( flags & 2048 ) && ( !previous || now <= previous ) );
}

constexpr bool PushActorSP( int flags, bool player, bool npc, bool grounded ) {
	return ( !( flags & 32 ) || grounded ) && ( flags & 1 ? player : !( flags & 8 ) || npc );
}

enum class pushReceiver_t {
	JumpPad,
	Linear,
	Target
};

// BG_TouchJumpPad admits both kinds of flight. Academy's server checks
// PM_FLOAT but not PM_JETPACK for Use_target_push, and neither for LINEAR.
constexpr bool PushFlightJK3MP( pushReceiver_t receiver, bool jetpack, bool floating ) {
	if ( receiver == pushReceiver_t::JumpPad ) {
		return true;
	}
	return !jetpack && ( !floating || receiver == pushReceiver_t::Target );
}

constexpr bool PushJumpPadMP( gameTitle_t title, int flags, bool prediction ) {
	// CG_TouchTriggerPrediction always calls BG_TouchJumpPad. Only the
	// Academy server runs the additional linear touch rules.
	return prediction || title == GAME_JK2 || !( flags & 4 );
}

} // namespace jkx
