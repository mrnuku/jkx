// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/Marksman.h"

namespace jkx {
enum class cloakOrder_t {
	Keep,
	Hide,
	Reveal
};

// Academy saboteurs keep their current state while a timer is running.
// In particular, waiting out decloakwait does not itself break the cloak.
constexpr cloakOrder_t SaboteurOrderJK3( bool request, bool shields, bool cloaked, bool canCloak, bool canReveal ) {
	if ( request && !canCloak ) {
		return cloakOrder_t::Keep;
	}
	if ( request && shields ) {
		return cloaked ? cloakOrder_t::Keep : cloakOrder_t::Hide;
	}
	return cloaked && canReveal ? cloakOrder_t::Reveal : cloakOrder_t::Keep;
}

// CP_HORZ_DIST_COLL flattens the second search in both games. Academy
// also flattens that pass's visibility range test. Thermal always does.
constexpr bool SpecialistPointSP( bool academy, bool thermal, bool second, float collectionSquared,
								  float distanceSquared, float horizontalSquared, float visRange ) {
	const float range = thermal || ( academy && second ) ? horizontalSquared : distanceSquared;
	return collectionSquared < 512 * 512 && range <= visRange * visRange;
}
}
