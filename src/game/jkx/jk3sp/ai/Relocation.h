#pragma once

#include "../../GameVariant.h"

namespace jkx {
// Clear the current node and path cursor without discarding the assigned
// destination. A vertical move alone can leave stale AAS nodes in use.
constexpr bool InvalidateRouteAfterRelocation( gameVariant_t variant, int &currentArea, int &pathArea, int &pathLength,
											   int &pathTime ) {
	if ( variant != gameVariant_t::JK3SP ) {
		return false;
	}
	currentArea = 0;
	pathArea	= 0;
	pathLength	= 0;
	pathTime	= 0;
	return true;
}
} // namespace jkx
