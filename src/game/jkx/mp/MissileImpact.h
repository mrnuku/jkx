// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "DeadSaberPolicy.h"

namespace jkx {
enum class missileGuardMP_t {
	Miss,
	Absorb,
	Deflect,
	Reflect
};

constexpr missileGuardMP_t MissileGuardMP( bool blade, bool parry, int effectiveRank ) {
	// Physical contact with the blade still blocks during cooldown. Only
	// effective rank one absorbs. A reduced zero reflects like rank three.
	if ( !blade && !parry ) {
		return missileGuardMP_t::Miss;
	}
	return effectiveRank == 1	? missileGuardMP_t::Absorb
		   : effectiveRank == 2 ? missileGuardMP_t::Deflect
								: missileGuardMP_t::Reflect;
}

enum class missilePoseMP_t {
	Check,
	Quadrant,
	None
};

constexpr missilePoseMP_t MissileBladePoseMP( bool academy, bool blade, bool busy ) {
	if ( !academy || !blade ) {
		return missilePoseMP_t::Check;
	}
	return busy ? missilePoseMP_t::None : missilePoseMP_t::Quadrant;
}

constexpr bool FlechetteGrenadeMP( gameVariant_t variant, bool grenade ) {
	return grenade && ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP );
}

enum class flechetteEventMP_t {
	Contact,
	Impact,
	Fuse
};

struct flechetteBurstMP_t {
	bool apply;
	bool ignoreContact;
	bool countAccuracy;
};

constexpr flechetteBurstMP_t FlechetteBurstMP( flechetteEventMP_t event, bool blown ) {
	// Contact invokes the still-armed think function instead of direct
	// damage. G_MissileImpact then supplies its own ordinary splash.
	if ( event == flechetteEventMP_t::Impact ) {
		return { true, true, true };
	}
	return { !blown, false, false };
}

constexpr float FlechettePowerMP( float power, int base ) {
	return base > 0 ? power * 60.0f / base : 0.0f;
}

constexpr float MissileSnapMP( float contact, float base ) {
	// Both releases truncate towards zero even for negative coordinates.
	return float( int( contact ) + int( base > contact ) );
}
} // namespace jkx
