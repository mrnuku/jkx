// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_RegisterClientModelname leaves Siege classes and Jedi vs Merc
// characters in their authored colors instead of forcing team skins.
constexpr bool TeamAppearanceMP( bool teamGame, bool academy, bool siege, bool jediMerc ) {
	return teamGame && ( !academy || ( !siege && !jediMerc ) );
}
} // namespace jkx
