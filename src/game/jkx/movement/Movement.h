#pragma once
#include "../GameVariant.h"

namespace jkx {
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
