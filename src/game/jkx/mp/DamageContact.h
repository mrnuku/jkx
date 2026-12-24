#pragma once
#include "../vehicle/Mount.h"
#include "../entity/Glass.h"

namespace jkx {
// Preserve the caller's contact for this hit only. Radius attacks supply
// the explosion origin and line attacks the compensated trace endpoint.
inline void DamageAtContactMP( idEntity &victim, idEntity *inflictor, idEntity *attacker, const idVec3 &dir,
							   const char *damageDefName, float scale, int location, const idVec3 &point ) {
	if ( gameLocal.isMultiplayer && victim.IsType( idPlayer::Type ) && victim.GetGameTitle( ) != TITLE_UNSET ) {
		static_cast<idPlayer &>( victim ).DamageAtContact( inflictor, attacker, dir, damageDefName, scale, location,
														   &point );
	} else if ( gameLocal.isMultiplayer && victim.IsType( jkxMount::Type ) ) {
		static_cast<jkxMount &>( victim ).DamageAtContactJK3MP( inflictor, attacker, dir, damageDefName, scale,
																location, point );
	} else if ( victim.IsType( jkxGlass::Type ) ) {
		static_cast<jkxGlass &>( victim ).DamageAtContact( inflictor, attacker, dir, damageDefName, scale, location,
														   point );
	} else {
		victim.Damage( inflictor, attacker, dir, damageDefName, scale, location );
	}
}
}
