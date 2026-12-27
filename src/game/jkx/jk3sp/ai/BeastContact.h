#pragma once

namespace jkx {
// Raven admits head and waist on rancor bites one level before wampa slashes.
constexpr bool BeastFullCutJK3SP( bool wampa, int level ) {
	return level >= ( wampa ? 4 : 3 );
}

// The second swallow contact only retries a kill that failed at the first contact.
constexpr bool RancorSwallowCutJK3SP( bool first, int health ) {
	return first || health > 0;
}
}
