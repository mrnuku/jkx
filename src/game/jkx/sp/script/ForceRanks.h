#pragma once

#include "../../jk3sp/script/ForceRanks.h"

namespace jkx {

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
	if ( !idStr::Icmp( field, "SET_SABER_THROW" ) ) {
		return npc ? "force_saber_throw_level" : "saber_throw";
	}
	if ( !idStr::Icmp( field, "SET_SABER_DEFENSE" ) ) {
		return "saber_defense";
	}
	if ( !idStr::Icmp( field, "SET_FORCE_MINDTRICK_LEVEL" ) ) {
		return npc ? "force_telepathy_level" : "force_mindtrick_level";
	}
	static const char *const common[][ 2 ] = {
		{ "SET_FORCE_JUMP_LEVEL", "force_jump_level" },			 { "SET_FORCE_PUSH_LEVEL", "force_push_level" },
		{ "SET_FORCE_PULL_LEVEL", "force_pull_level" },			 { "SET_FORCE_SPEED_LEVEL", "force_speed_level" },
		{ "SET_FORCE_HEAL_LEVEL", "force_heal_level" },			 { "SET_FORCE_GRIP_LEVEL", "force_grip_level" },
		{ "SET_FORCE_LIGHTNING_LEVEL", "force_lightning_level" } };
	for ( const char *const( &power )[ 2 ] : common ) {
		if ( !idStr::Icmp( field, power[ 0 ] ) ) {
			return power[ 1 ];
		}
	}
	return academy ? ForceRankJK3( field, npc ) : NULL;
}

} // namespace jkx
