// Copyright (C) 2026 JKX
#pragma once

class idAnimator;
class idPlayer;
class idVec4;

namespace jkx {
// Item_Model_Paint rotates continuously, even between whole degrees.
constexpr float PreviewYawJK3( float angle, int time, int rotation ) {
	return rotation ? angle + float( time ) / rotation : angle;
}

constexpr int PreviewFrameJK3( int elapsed, int duration, bool loop ) {
	if ( elapsed <= 0 || duration <= 0 ) {
		return 0;
	}
	return loop ? elapsed % duration : ( elapsed < duration ? elapsed : duration );
}

void PreviewTalkingHeadJK3SP( const idPlayer &player, idAnimator &pose, int time );

// UI_SaberDrawBlades validates standalone arena hilts without applying
// UI_GetSaberForMenu's move-category substitutions.
enum class previewHilt_t {
	SELECTED,
	SINGLE,
	STAFF
};

constexpr previewHilt_t PreviewHilt( bool character, int category, bool single, bool none ) {
	if ( character && category == 5 && ( single || none ) ) {
		return previewHilt_t::STAFF;
	}
	if ( character && category >= 1 && category <= 4 && !single ) {
		return previewHilt_t::SINGLE;
	}
	return previewHilt_t::SELECTED;
}

// A restored GUI retains its row and description, but a completed selection
// is not another activation. Rebuild the base pose without replaying its cue.
constexpr int PreviewMoveSelection( int selected, bool replay ) {
	return replay ? selected : -1;
}
}

class jkxSaberPreview {
public:
	static void Clear( );
	static bool DrawCreation( const char *model, int color, int time );
	static void DrawTest( idPlayer &player );
	static bool DrawLoadout( idPlayer &player, const idVec4 &rect, int category, const char *primary,
							 const char *secondary, const char *rightColor, const char *leftColor, float yaw,
							 float primaryY, float primaryX = 0 );
	static bool Draw( idPlayer &player, const idVec4 &rect, int category, const char *primary, const char *secondary,
					  const char *animation, float yaw, int move = -2, bool replay = false );

	static bool RenderLoadout( const idVec4 &rect, int category, const char *primary, const char *secondary,
							   const char *rightColor, const char *leftColor, float yaw, float primaryY, float primaryX,
							   bool retained );
};
