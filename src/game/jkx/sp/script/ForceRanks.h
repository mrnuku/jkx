// Copyright (C) 2026 JKX
#pragma once

#include "../../jk3sp/script/ForceRanks.h"

namespace jkx {

// The first nine retail power indices are also the holocron bit order.
static const char *const holocronRanksSP[][ 3 ] = {
	{ "SET_FORCE_HEAL_LEVEL", "force_heal_level", NULL },
	{ "SET_FORCE_JUMP_LEVEL", "force_jump_level", NULL },
	{ "SET_FORCE_SPEED_LEVEL", "force_speed_level", NULL },
	{ "SET_FORCE_PUSH_LEVEL", "force_push_level", NULL },
	{ "SET_FORCE_PULL_LEVEL", "force_pull_level", NULL },
	{ "SET_FORCE_MINDTRICK_LEVEL", "force_mindtrick_level", "force_telepathy_level" },
	{ "SET_FORCE_GRIP_LEVEL", "force_grip_level", NULL },
	{ "SET_FORCE_LIGHTNING_LEVEL", "force_lightning_level", NULL },
	{ "SET_SABER_THROW", "saber_throw", "force_saber_throw_level" } };

// A zero-count pickup can teach a power without granting a level.
// Script SET overrides the known bit as well as the numeric rank.
inline int ScriptHolocronMaskSP( const char *field, int known, int rank ) {
	int bit = 1;
	for ( const char *const( &power )[ 3 ] : holocronRanksSP ) {
		if ( !idStr::Icmp( field, power[ 0 ] ) ) {
			return rank ? known | bit : known & ~bit;
		}
		bit <<= 1;
	}
	return known;
}

// Q3_SetForcePowerLevel addresses the same power on players and NPCs.
// The imported NPC profiles name three ranks after their FP_* fields.
inline const char *ForceRankSP( const char *field, float value, bool academy, bool npc ) {
	const bool offense = !idStr::Icmp( field, "SET_SABER_OFFENSE" );
	// Academy permits saber style IDs up to SS_STAFF for offense alone.
	if ( !( value >= 0 && value <= ( academy && offense ? 7 : 3 ) ) || value != int( value ) ) {
		return NULL;
	}
	if ( offense ) {
		return "saber_offense";
	}
	if ( !idStr::Icmp( field, "SET_SABER_DEFENSE" ) ) {
		return "saber_defense";
	}
	for ( const char *const( &power )[ 3 ] : holocronRanksSP ) {
		if ( !idStr::Icmp( field, power[ 0 ] ) ) {
			return npc && power[ 2 ] ? power[ 2 ] : power[ 1 ];
		}
	}
	return academy ? ForceRankJK3( field, npc ) : NULL;
}

} // namespace jkx
