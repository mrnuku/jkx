#pragma once

#include "../../mp/ArenaTeam.h"

namespace jkx {
// CG_GetClassCount reads the team's installed class. A userinfo request
// can precede the reinforcement that actually changes the player's kit.
constexpr int SiegeRosterSlotJK3MP( bool spectator, int team, int side, int approvedSide, int slot, int count ) {
	return !spectator && team == side && approvedSide == side && slot > 0 && slot <= count && count <= 16 ? slot : 0;
}

constexpr bool CurrentSiegeChoiceJK3MP( bool spectating, int side, int slot, int selectedSide, int selectedSlot ) {
	return !spectating && slot > 0 && side == selectedSide && slot == selectedSlot;
}

// Item_TextScroll_MaxScroll leaves one line of context on the last page.
// siege_class.menu uses an 85-unit viewport and a 13-unit line height.
constexpr int siegeDescriptionRows = 85 / 13;

constexpr int SiegeScrollLimitJK3MP( int lines ) {
	return lines < siegeDescriptionRows ? 0 : lines - siegeDescriptionRows + 1;
}

constexpr int SiegeScrollPositionJK3MP( int first, int limit ) {
	return first < 0 ? 0 : first > limit ? limit : first;
}

constexpr bool SiegeScrollHitJK3MP( int x, int y ) {
	return x >= 327 && x < 627 && y >= 356 && y < 441;
}

constexpr int SiegeThumbJK3MP( int first, int limit ) {
	return 373 + ( limit > 0 ? 35 * first / limit : 0 );
}

// siege_class.menu places these two actions beside the team icons.
// The captions are decorations. Rect_ContainsPoint excludes the border.
constexpr teamRequestMP_t SiegeTeamHitJK3MP( int x, int y ) {
	if ( x > 556 && x < 588 ) {
		if ( y > 45 && y < 77 ) {
			return teamRequestMP_t::SPECTATOR;
		}
		if ( y > 85 && y < 117 ) {
			return teamRequestMP_t::AUTO;
		}
	}
	return teamRequestMP_t::COUNT;
}

constexpr teamRequestMP_t NextSiegeActionJK3MP( int side, teamRequestMP_t focus ) {
	return focus == teamRequestMP_t::SPECTATOR			 ? teamRequestMP_t::AUTO
		   : focus == teamRequestMP_t::AUTO || side != 2 ? teamRequestMP_t::COUNT
														 : teamRequestMP_t::SPECTATOR;
}

constexpr int SiegeObjectiveHitJK3MP( int side, int x, int y ) {
	const int left = side == 1 ? 22 : 273;
	if ( x <= left || x >= left + 24 || y <= 120 || y >= 360 ) {
		return 0;
	}
	const int offset = ( y - 120 ) % 30;
	return offset > 0 && offset < 24 ? 1 + ( y - 120 ) / 30 : 0;
}

constexpr int SiegeFooterJK3MP( int x, int y ) {
	return y >= 460 && y < 486 ? ( x >= 325 && x < 475 ? 1 : x >= 480 && x < 630 ? 2 : 0 ) : 0;
}

constexpr int SiegeClassHitJK3MP( int x, int y ) {
	return y >= 165 && y < 210 && x >= 328 && x < 628 && ( x - 328 ) % 51 < 45 ? ( x - 328 ) / 51 : -1;
}

constexpr int SiegeSideHitJK3MP( int x, int y ) {
	return x >= 355 && x < 400 && y >= 66 && y < 111 ? 1 : x >= 455 && x < 500 && y >= 67 && y < 112 ? 2 : 0;
}

constexpr int SiegeButtonClassJK3MP( int button ) {
	constexpr int order[] = { 0, 5, 4, 1, 2, 3 };
	return button >= 0 && button < 6 ? order[ button ] : -1;
}
}
