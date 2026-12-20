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
} // namespace jkx
