// Copyright (C) 2026 JKX
#pragma once

#include "../mp/ForcePowers.h"
#include "../mp/Roll.h"
#include "../jk3/movement/Recovery.h"

namespace jkx {
// A roll always owns both channels. The existing per-move snapshot bit
// is unused for these four directions, so it can distinguish a back
// recovery from an ordinary roll without changing the jump payload.
constexpr const char *RollGetupClipMP( jumpMove_t move, bool jumpLegsOnly ) {
	if ( !jumpLegsOnly || !InRollMP( move ) ) {
		return nullptr;
	}
	return move == jumpMove_t::RollForward ? "BOTH_GETUP_BROLL_F"
		   : move == jumpMove_t::RollBack  ? "BOTH_GETUP_BROLL_B"
		   : move == jumpMove_t::RollLeft  ? "BOTH_GETUP_BROLL_L"
										   : "BOTH_GETUP_BROLL_R";
}

// G_SpecialRollGetup only handles actors on their back. A single
// horizontal axis takes precedence over upmove, even without a saber.
constexpr jumpMove_t SpecialRollGetupMP( int forward, int right ) {
	return forward && right ? jumpMove_t::None : RollForDirectionMP( forward, right );
}

constexpr bool ProneMP( handExtend_t hand ) {
	return hand == handExtend_t::Knockdown || hand == handExtend_t::QuickKnockdown;
}

// ForceThrow compares the effective ranks even when the target cannot
// counter. Only a two-rank advantage reaches beyond point-blank range.
constexpr bool ThrowKnockdownJK3MP( int rank, int defense, float distance, bool mounted ) {
	return !mounted && rank == 3 && defense < rank && distance <= 64 * ( rank - defense - 1 );
}

constexpr int UpdateKnockdownJK3MP( handExtend_t &hand, int &until, int now, int upmove, bool rolled ) {
	if ( !KnockedDown( hand ) || now <= until ) {
		return 0;
	}
	if ( !ProneMP( hand ) || rolled ) {
		hand  = handExtend_t::None;
		until = 0;
	} else if ( upmove ) {
		// The fallback in G_SpecialRollGetup rewrites the deadline before
		// WP_ForcePowersUpdate checks the timeout. No rank gate or launch.
		hand  = handExtend_t::ForceGetup;
		until = now + 500;
	} else if ( now - until > 4000 ) {
		if ( hand == handExtend_t::QuickKnockdown ) {
			hand  = handExtend_t::QuickGetup;
			until = now + 500;
			return 300;
		}
		hand  = handExtend_t::Getup;
		until = now + 1000;
	} else {
		// quickerGetup is cleared on the first attempt, even if we wait.
		hand = handExtend_t::Knockdown;
	}
	return 0;
}

inline rollCommandMP_t RollGetupCommandMP( const char *clip, int remaining, int length, float speed ) {
	const rollCommandJK3_t cmd = CmdForRollJK3( clip, remaining, remaining, length );
	// BG_AdjustClientSpeed slows only BOTH_ROLL_B, not BOTH_GETUP_BROLL_B.
	return { cmd.forward, cmd.right, CmdForRollMP( true, jumpMove_t::RollForward, remaining, speed ).speed,
			 cmd.active };
}
} // namespace jkx
