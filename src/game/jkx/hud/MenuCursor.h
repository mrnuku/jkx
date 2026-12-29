// Copyright (C) 2026 JKX
#pragma once

class idUserInterface;

namespace jkx {
// UI_Refresh anchors the graphic at the hit point. Only Academy arena
// menus shrink the cursor. The other three paths use the full 48 units.
constexpr int CursorExtent( bool academy, bool multiplayer ) {
	return academy && multiplayer ? 40 : 48;
}

void DrawMenuCursor( bool academy, bool multiplayer, float x, float y, bool centered = false );
idUserInterface *FailurePanels( );
void ReleaseMenuArt( );
} // namespace jkx
