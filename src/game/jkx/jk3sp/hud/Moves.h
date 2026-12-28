// Copyright (C) 2026 JKX
#pragma once

class idPlayer;
class idAnimator;

namespace jkx {

constexpr int MOVE_CATEGORY_COUNT = 6;

bool MoveCategoryAvailable( const idPlayer &player, int category );
int MoveCount( int category );
// Unlocalized keys in classic_moves_text.
const char *MoveCategoryTitle( int category );
const char *MoveTitle( int category, int index );
const char *MoveDescription( int category, int index );
const char *MoveAnimation( int category, int index );

struct movePreview_t {
	// Use the UI clock even while game time is paused. Index -1 selects
	// the category's base pose without starting a demonstration.
	bool Select( idPlayer &player, idAnimator &rig, int category, int index, int now );
	void Update( idPlayer &player, idAnimator &rig, int now );

private:
	int			categoryIndex = 0;
	int			deadline	  = 0;
	const char *current		  = nullptr;
};

} // namespace jkx
