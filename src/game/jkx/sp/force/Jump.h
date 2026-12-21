#pragma once

namespace jkx {
// WP_ForcePowerRun runs before PM_CheckJump. The first command to clear
// normal jump height starts levitation, and only a later command pays for it.
constexpr bool JumpDrainDueSP( bool active, int up, int now, int deadline ) {
	return active && up > 10 && now > deadline;
}

constexpr bool JumpHeldSP( int up, bool charged ) {
	// Pmove clears JUMP_HELD below 10. Once the first drain has set
	// forceJumpCharge, stopping levitation locks it out until touchdown.
	return up >= 10 && ( !charged || up > 10 );
}

constexpr bool ExtendAscentSP( float height, float ordinary, float cap, int energy ) {
	return height < cap && ( height <= ordinary || energy > 0 );
}

constexpr float JumpSpeedSP( float height, float cap, float strength, float base ) {
	return ( cap - height ) / cap * strength / 10.0f + base;
}

constexpr float JumpCoastSP( float height, float ordinary, float cap, float speed, float base ) {
	// Without power keep normal jump momentum only with enough headroom.
	return height > ordinary && height < cap - ordinary ? ( speed > base ? base : speed ) : 0.0f;
}

constexpr bool JumpAtCapSP( float start, float height, float speed, float seconds, float cap ) {
	// PM_AirMove tests forceJumpZStart as a sentinel even on release.
	return start != 0.0f && speed > 0.0f && height + speed * seconds >= cap;
}
}
