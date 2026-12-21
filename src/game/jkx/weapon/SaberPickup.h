#pragma once

class idDict;
class idPlayer;
class idVec3;

namespace jkx {
// Raven's first Academy pickup can fill the off hand. The existing
// two-handed hilt matters only if the player already owned the weapon.
constexpr bool ReplacePrimarySaberJK3( bool hadSaber, bool solo, bool newTwoHanded, bool currentTwoHanded ) {
	return solo || newTwoHanded || ( hadSaber && currentTwoHanded );
}

const char *PickupSaberColorJK3( const char *name );
void PickupSaberColorsJK3( idDict &args, const idDict &item, const idDict *hilt, int slot );
idVec3 SaberNameTint( const char *name );
bool PickupSaber( idPlayer &actor, const idDict &item, bool updateHud );
}
