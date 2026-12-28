// Copyright (C) 2026 JKX
#pragma once
#include "../vehicle/Mount.h"
#include "../entity/Glass.h"

namespace jkx {
bool DamageMarkContact( idEntity &victim, idEntity *inflictor, idEntity *attacker, const idVec3 &dir,
						const char *damageDefName, float scale, int location, const idVec3 &point );

// Preserve the caller's contact for this hit only. Radius attacks supply
// the explosion origin and line attacks the compensated trace endpoint.
inline void DamageAtContactMP( idEntity &victim, idEntity *inflictor, idEntity *attacker, const idVec3 &dir,
							   const char *damageDefName, float scale, int location, const idVec3 &point,
							   bool direct = true ) {
	if ( gameLocal.isMultiplayer && victim.IsType( idPlayer::Type ) && victim.GetGameTitle( ) != TITLE_UNSET ) {
		static_cast<idPlayer &>( victim ).DamageAtContact( inflictor, attacker, dir, damageDefName, scale, location,
														   &point );
	} else if ( gameLocal.isMultiplayer && victim.IsType( jkxMount::Type ) ) {
		static_cast<jkxMount &>( victim ).DamageAtContactJK3MP( inflictor, attacker, dir, damageDefName, scale,
																location, point );
	} else if ( victim.IsType( jkxGlass::Type ) ) {
		static_cast<jkxGlass &>( victim ).DamageAtContact( inflictor, attacker, dir, damageDefName, scale, location,
														   point );
	} else if ( !direct || !victim.IsType( idAI::Type ) ||
				!DamageMarkContact( victim, inflictor, attacker, dir, damageDefName, scale, location, point ) ) {
		victim.Damage( inflictor, attacker, dir, damageDefName, scale, location );
	}
}
}
