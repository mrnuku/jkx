#pragma once

#include "../GameVariant.h"

namespace jkx {
constexpr bool ScriptPlacement( gameVariant_t variant, bool client ) {
	return !client &&
		   ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP );
}

// Live players retain script-owned contents across movement commands.
// Death, spectator mode and noclip still own their native hulls.
constexpr bool UseScriptContents( gameVariant_t variant, bool client, bool noclip, bool spectator, int health ) {
	return ScriptPlacement( variant, client ) && !noclip && !spectator && health > 0;
}

// SpotWouldTelefrag2 tests the proposed contents, including non-client solids.
constexpr bool BlocksPlacement( bool self, int contents, int otherContents ) {
	return !self && ( contents & otherContents ) != 0;
}
}
