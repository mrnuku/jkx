// Copyright (C) 2026 JKX
#pragma once

#include "../combat/HitLocation.h"
#include "LocationScale.h"

namespace jkx {
inline int LocationDamageJK3MP( int damage, hitLoc_t region, const idEntity *attacker, const idDict &damageDef,
								const idVec3 *point ) {
	if ( !point || !attacker || !attacker->IsType( idActor::Type ) ) {
		return damage;
	}
	const char *name  = damageDef.GetString( "classname" );
	const bool	saber = !idStr::Icmp( name, "damage_saber_1" ) || !idStr::Icmp( name, "damage_saber_2" ) ||
						!idStr::Icmp( name, "damage_saber_3" ) || !idStr::Icmp( name, "damage_saber_contact" );
	// WP_FireConcussionAlt sets DAMAGE_NO_HIT_LOC even on direct hits.
	const bool noHitLoc = damageDef.GetBool( "noHitLoc" ) || !idStr::Icmp( name, "concussion_alt_damage" );
	return LocationBasedDamageModifierJK3MP( damage, region, saber, noHitLoc );
}
}
