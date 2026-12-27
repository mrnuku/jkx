#pragma once

class idActor;

namespace jkx {
void CaptiveScreamJK3SP( idActor &victim );

// Rancor_Attack and Wampa_Attack switch on the current pose again for
// attack_dmg2. A pending second hit cannot fire a different single-hit move.
template<class PoseTest> constexpr bool BeastSecondContactJK3SP( bool wampa, const PoseTest &playing ) {
	return wampa ? playing( "BOTH_ATTACK1" ) || playing( "BOTH_ATTACK2" )
				 : playing( "BOTH_MELEE2" ) || playing( "BOTH_ATTACK3" );
}

// Raven admits head and waist on rancor bites one level before wampa slashes.
constexpr bool BeastFullCutJK3SP( bool wampa, int level ) {
	return level >= ( wampa ? 4 : 3 );
}

// The second swallow contact only retries a kill that failed at the first contact.
constexpr bool RancorSwallowCutJK3SP( bool first, int health ) {
	return first || health > 0;
}
}
