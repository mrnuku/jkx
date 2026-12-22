#pragma once

namespace jkx {

enum class arenaOrder_t {
	Default,
	Cinematic,
	Search,
	Wander
};

constexpr arenaOrder_t ArenaOrderJK3MP( bool wampa, int flags, bool enemy ) {
	// NPC_RunBehavior consumes cinematic orders before the class dispatcher.
	// Wampa_Default tests SEARCH before WANDER when both flags were set.
	if ( flags & 32 ) {
		return arenaOrder_t::Cinematic;
	}
	if ( wampa && !enemy ) {
		if ( flags & 2 ) {
			return arenaOrder_t::Search;
		}
		if ( flags & 1 ) {
			return arenaOrder_t::Wander;
		}
	}
	return arenaOrder_t::Default;
}

} // namespace jkx
