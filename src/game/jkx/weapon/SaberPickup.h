// Copyright (C) 2026 JKX
#pragma once

class idDict;
class idPlayer;
class idActor;
class idVec3;

namespace jkx {
// Raven's first Academy pickup can fill the off hand. The existing
// two-handed hilt matters only if the player already owned the weapon.
constexpr bool ReplacePrimarySaberJK3( bool hadSaber, bool solo, bool newTwoHanded, bool currentTwoHanded ) {
	return solo || newTwoHanded || ( hadSaber && currentTwoHanded );
}

constexpr const char *NPCBladeColorKeyJK3( int slot ) {
	return slot == 2 ? "saber2Color" : "saberColor";
}

const char *PickupSaberColorJK3( const char *name );
void PickupSaberColorsJK3( idDict &args, const idDict &item, const idDict *hilt, int slot );
idVec3 SaberNameTint( const char *name );

// OpenJK's optional swap considers the world side only when both hands are occupied.
constexpr int ExchangeHandJK3( bool had, bool replace, bool dual, bool right ) {
	return !had || replace || ( dual && right ) ? 1 : 2;
}

bool DropSaberItemJK3( idActor &actor, int slot, const idVec3 &position, const idVec3 &velocity, const idDict *source );
bool PickupSaber( idPlayer &actor, const idDict &item, bool updateHud, const idVec3 &position );
}
