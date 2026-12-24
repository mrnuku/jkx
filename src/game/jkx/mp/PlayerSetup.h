#pragma once

#include "ArenaTeam.h"
#include "ForceMenu.h"

namespace jkx {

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
	HEAD
};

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
		case control::SPECTATE:
		case control::HEAD:
			return true;
		case control::SABER:
			return menu.academy;
		case control::ROLE:
			return menu.chooseJedi;
		case control::SIDE:
		case control::FORCE:
			return !special && menu.jedi && !menu.AllocationDisabled( ) &&
				   ( action != control::SIDE || menu.CanChangeSide( ) );
		case control::COLOR:
			return !menu.academy && !menu.teams && menu.powers.level[ forceLoadout_t::SaberOffense ] > 0;
		case control::SKIN:
			return !menu.teams;
		default:
			return false;
	}
}

constexpr teamRequestMP_t SetupTeamMP( setupActionMP_t action ) {
	using control = setupActionMP_t;
	return action == control::JOIN		 ? teamRequestMP_t::AUTO
		   : action == control::RED		 ? teamRequestMP_t::RED
		   : action == control::BLUE	 ? teamRequestMP_t::BLUE
		   : action == control::SPECTATE ? teamRequestMP_t::SPECTATOR
										 : teamRequestMP_t::COUNT;
}

constexpr int SetupHeadHitMP( bool academy, int x, int y, int first, int count ) {
	// Outcast scrolls horizontally. Academy reserves a vertical track.
	const int index = first + ( y / 64 ) * 6 + x / 64;
	return x >= 0 && x < 384 && y >= 0 && y < ( academy ? 192 : 64 ) && index < count ? index : -1;
}

constexpr int SetupColorMP( int color, int direction ) {
	return ( color + ( direction < 0 ? 5 : 1 ) ) % 6;
}

} // namespace jkx
