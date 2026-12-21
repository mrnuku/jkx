#pragma once

class idDict;
class idPlayer;

namespace jkx {
// Raven's first Academy pickup can fill the off hand. The existing
// two-handed hilt matters only if the player already owned the weapon.
constexpr bool ReplacePrimarySaberJK3( bool hadSaber, bool solo, bool newTwoHanded, bool currentTwoHanded ) {
	return solo || newTwoHanded || ( hadSaber && currentTwoHanded );
}

bool PickupSaber( idPlayer &actor, const idDict &item, bool updateHud );
}
