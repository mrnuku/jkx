#pragma once
#include "../GameVariant.h"

namespace jkx {
// PM_SetBounds and PM_CheckDuck use a box about a point 24 units above
// the feet. Q4 measures both the top of the hull and the eye from the floor.
constexpr bool MultiplayerBounds( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP;
}

constexpr float PlayerHalfWidth( gameVariant_t variant, float standard ) {
	return variant == gameVariant_t::NONE ? standard : MultiplayerBounds( variant ) ? 15.0f : 16.0f;
}

constexpr float HullHeight( bool crouched ) {
	return 24.0f + ( crouched ? 16.0f : 40.0f );
}

constexpr float ViewHeight( bool crouched ) {
	return HullHeight( crouched ) - 4.0f;
}

constexpr float DeadHeight( gameVariant_t variant, float standard ) {
	return MultiplayerBounds( variant ) ? 24.0f - 8.0f : standard;
}

constexpr float DeadViewHeight( gameVariant_t variant, float standard ) {
	return MultiplayerBounds( variant ) ? 24.0f - 16.0f : standard;
}

struct movementState_t {
	gameVariant_t variant;
	bool		  grounded;
	int			  lastGround;
	int			  poseEnd;

	bool Campaign( ) const {
		return variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP;
	}

	bool Academy( ) const {
		return variant == gameVariant_t::JK3SP;
	}
};
} // namespace jkx
