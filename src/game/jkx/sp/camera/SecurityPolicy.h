// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum securityCommand_t {
	SECURITY_IDLE,
	SECURITY_LEAVE,
	SECURITY_JUMP,
	SECURITY_CYCLE
};

constexpr securityCommand_t SecurityCommand( bool outcast, bool moving, int up, bool block, bool use ) {
	if ( up > 0 ) {
		return SECURITY_JUMP;
	}
	if ( moving || up < 0 || ( outcast && block ) ) {
		return SECURITY_LEAVE;
	}
	return use ? SECURITY_CYCLE : SECURITY_IDLE;
}

constexpr bool SecurityCycleReady( int command, int now, int deadline ) {
	return command == SECURITY_CYCLE && now > deadline;
}

// ClientThink reserves jump for non-jumping ground NPCs. Flying actors
// need upmove for steering. Only Outcast also has the manual block exit.
constexpr securityCommand_t RemoteViewExitSP( bool outcast, bool jumpToExit, bool jump, bool block ) {
	if ( jumpToExit ) {
		return jump ? SECURITY_JUMP : SECURITY_IDLE;
	}
	return outcast && block ? SECURITY_LEAVE : SECURITY_IDLE;
}
} // namespace jkx
