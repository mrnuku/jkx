// Copyright (C) 2026 JKX
#pragma once

#include "../hud/ListCapture.h"

#include "../hud/MenuCondition.h"
#include "ArenaTeam.h"
#include "ForceMenu.h"

namespace jkx {

// Menu_Paint advances the timed slot even while its item is hidden.
// Both player pages give the Apply backing slot 3 and omit the interval.
struct setupAppearanceMP_t {
	int count = 0;
	int next  = 0;

	constexpr bool Paint( int slot, int now, int interval ) {
		if ( slot > count && next < now ) {
			++count;
			next = now + interval;
		}
		return slot <= count;
	}
};

enum class setupActionMP_t {
	NONE,
	APPLY,
	JOIN,
	RED,
	BLUE,
	SPECTATE,
	FORCE,
	SIDE,
	ROLE,
	SABER,
	COLOR,
	SKIN,
	HEAD,
	NAME,
	CUSTOM,
	MODEL
};

// Script_SetPlayerHead is an independent Outcast menu request. The
// portrait feeder intentionally leaves it alone when synchronizing skins.
constexpr const char *SetupModelRequestMP( bool academy, bool head ) {
	if ( head ) {
		return academy ? nullptr : "team_headmodel";
	}
	return academy ? "model" : "team_model";
}

// Ownerdraws accept either mouse button or Enter. Only the portrait
// feeder uses directional keys for selection on ingame_player.
constexpr bool SetupActivateMP( setupActionMP_t action, bool accept ) {
	return accept || action == setupActionMP_t::HEAD;
}

constexpr int SetupSkinMP( const forceMenu_t &menu, int team, int held ) {
	// UI_UpdateForceStatus leaves the selected skin alone for True Jedi.
	// Only Academy remembers a non-team color when reopening the page.
	if ( menu.academy && ( menu.chooseJedi || !menu.teams ) ) {
		return held;
	}
	return menu.teams && ( team == 1 || team == 2 ) ? team : 0;
}

// FEEDER_Q3HEADS stores the row after color filtering. The model family
// remains authoritative if another title or skin set reordered that list.
constexpr int SetupPortraitMP( int count, int family, int saved, bool custom ) {
	if ( custom || count <= 0 ) {
		return -1;
	}
	if ( family >= 0 && family < count ) {
		return family;
	}
	return saved >= 0 && saved < count ? saved : 0;
}

// UI_UpdateForceStatus and the per-item gametype predicates both apply.
// Outcast hides both side buttons once playing. Neither title filters
// the spectator's two buttons by Force alignment (disabled in Raven).
constexpr bool SetupActionMP( setupActionMP_t action, const forceMenu_t &menu, bool watching, bool special ) {
	using control = setupActionMP_t;
	switch ( action ) {
		case control::APPLY:
			return !watching;
		case control::JOIN:
			return watching;
		case control::RED:
		case control::BLUE:
			return menu.teams && ( menu.academy || watching );
		case control::MODEL:
		case control::SPECTATE:
		case control::NAME:
		case control::HEAD:
			return true;
		case control::CUSTOM:
		case control::SABER:
			return menu.academy;
		case control::ROLE:
			return menu.chooseJedi;
		case control::SIDE:
		case control::FORCE:
			return !special && menu.jedi && !menu.AllocationDisabled( ) &&
				   ( action != control::SIDE || menu.CanChangeSide( ) );
		case control::COLOR:
			return !menu.academy && ( !menu.teams || watching ) &&
				   menu.powers.level[ forceLoadout_t::SaberOffense ] > 0;
		case control::SKIN:
			return !menu.teams;
		default:
			return false;
	}
}

// Menu_ShowItemByName applies to every matching name OR group, including
// initially hidden decorations. The importer suffixes only storage keys.
constexpr bool SetupGroupMP( const forceMenu_t &menu, bool watching, const char *name, const char *group,
							 bool visible ) {
	const bool force = menu.jedi && !menu.AllocationDisabled( );
	const bool saber = menu.powers.level[ forceLoadout_t::SaberOffense ] > 0 || ( menu.academy && menu.freeSaber );
	if ( MenuMatches( name, group, "nosaber" ) ) {
		visible = !saber;
	} else if ( MenuMatches( name, group, "yessaber" ) ) {
		visible = saber;
	}
	// Outcast first reveals both nosaber captions, then suppresses the
	// configuration hint when saber attack cannot be bought.
	if ( !force && MenuMatches( name, group, "sabernoneconfigme" ) ) {
		return false;
	}
	if ( MenuMatches( name, group, "yesforce" ) ) {
		return force;
	}
	if ( MenuMatches( name, group, "noforce" ) ) {
		return !force;
	}
	if ( MenuMatches( name, group, "jedinonjedi" ) ) {
		return menu.chooseJedi;
	}
	if ( MenuMatches( name, group, "playerapply" ) ) {
		return SetupActionMP( setupActionMP_t::APPLY, menu, watching, false );
	}
	if ( MenuMatches( name, group, "playerforcejoin" ) ) {
		return SetupActionMP( setupActionMP_t::JOIN, menu, watching, false );
	}
	if ( MenuMatches( name, group, "playerforcered" ) || MenuMatches( name, group, "playerforceblue" ) ) {
		return SetupActionMP( setupActionMP_t::RED, menu, watching, false );
	}
	return visible || MenuMatches( name, group, "playerforcespectate" );
}

// Item_EnableShowViaCvar ignores a list with no cvarTest. The authored
// setup lists are numeric game types, stored as one bit per complete token.
constexpr bool SetupGateMP( bool hasTest, int gameType, int positive, int negative ) {
	if ( !hasTest ) {
		return true;
	}
	const int bit = gameType >= 0 && gameType <= 9 ? 1 << gameType : 0;
	return ( !positive || ( positive & bit ) ) && !( negative & bit );
}

constexpr teamRequestMP_t SetupTeamMP( setupActionMP_t action ) {
	using control = setupActionMP_t;
	return action == control::JOIN		 ? teamRequestMP_t::AUTO
		   : action == control::RED		 ? teamRequestMP_t::RED
		   : action == control::BLUE	 ? teamRequestMP_t::BLUE
		   : action == control::SPECTATE ? teamRequestMP_t::SPECTATOR
										 : teamRequestMP_t::COUNT;
}

// The list box scrolls along one axis. Academy's grid uses a six-entry
// stride for its arrows but still computes MaxScroll from element height.
struct setupScrollMP_t {
	bool academy;
	int	 count;
	int	 extent;
	int	 first;
	int	 cell = 64;

	constexpr int Limit( ) const {
		const int maximum = count + 1 - ( extent + cell - 1 ) / cell;
		return maximum > 0 ? maximum : 0;
	}

	constexpr int Clamp( int position ) const {
		return position < 0 ? 0 : position > Limit( ) ? Limit( ) : position;
	}

	constexpr int Thumb( ) const {
		return 17 + ( Limit( ) ? int( float( extent - 50 ) / Limit( ) * first ) : 0 );
	}

	constexpr int DrawThumb( int pointer, bool dragging ) const {
		const int thumb = dragging && pointer >= 25 && pointer <= extent - 25 ? pointer - 8 : Thumb( );
		return thumb > extent - 34 ? extent - 34 : thumb;
	}

	constexpr int Drag( int pointer ) const {
		if ( extent <= 50 ) {
			return 0;
		}
		// Scroll_ListBox_ThumbFunc rounds to a full row before clamping,
		// allowing the pointer to move outside the track during capture.
		const int stride = academy ? 6 : 1;
		return Clamp( ( pointer - 25 ) * ( Limit( ) / stride ) / ( extent - 50 ) * stride );
	}

	constexpr int MaxPage( ) const {
		return cell == 64 ? 6 : extent / cell;
	}

	// Raven's Academy grid yields Up to the preceding control at the
	// top, but Down into an incomplete row selects the final portrait.
	constexpr int Navigate( int current, int step, bool vertical, bool page ) const {
		const int target = current + step * ( vertical || page ? MaxPage( ) : 1 );
		if ( count <= 0 || ( vertical && target < 0 ) ) {
			return -1;
		}
		return target < 0 ? 0 : target >= count ? count - 1 : target;
	}

	// Outcast and OpenJK use the feeder width for page navigation,
	// including the Academy image grid. Arrow keys reveal whole rows.
	constexpr int PageFirst( int target ) const {
		return Clamp( target < first ? target : target >= first + MaxPage( ) ? target - MaxPage( ) + 1 : first );
	}

	constexpr int Step( int position ) const {
		if ( position > 0 && position < 16 ) {
			return academy ? -6 : -1;
		}
		if ( position > extent - 16 && position < extent ) {
			return academy ? 6 : 1;
		}
		// Item_ListBox_OverLB maps Academy's arrows to page presses and
		// leaves the gap on either side of the thumb inert.
		if ( !academy && position > 16 && position < Thumb( ) ) {
			return -MaxPage( );
		}
		if ( !academy && position > Thumb( ) + 16 && position < extent - 16 ) {
			return MaxPage( );
		}
		return 0;
	}

	constexpr int Reveal( int target ) const {
		const int stride   = academy ? 6 : 1;
		const int capacity = academy ? 18 : MaxPage( );
		if ( target < first ) {
			return Clamp( first - ( ( first - target + stride - 1 ) / stride ) * stride );
		}
		if ( target >= first + capacity ) {
			return Clamp( first + ( ( target - first - capacity ) / stride + 1 ) * stride );
		}
		return first;
	}
};

constexpr int SetupHeadHitMP( bool academy, int x, int y, int first, int count ) {
	// Outcast scrolls horizontally. Academy reserves a vertical track.
	const int index = first + ( ( academy ? y - 2 : y ) / 64 ) * 6 + x / 64;
	return x >= 0 && x < 384 && y >= 0 && y < ( academy ? 194 : 64 ) && index < count ? index : -1;
}

constexpr int SetupColorMP( int color, int direction ) {
	return ( color + ( direction < 0 ? 5 : 1 ) ) % 6;
}

} // namespace jkx
