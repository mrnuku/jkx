// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Local to one Damage call. Death-only shots must survive nested pain callbacks
// without contributing a second impulse or becoming persistent actor state.
struct damageImpulse_t {
	idVec3 direction = vec3_zero;
	int	   strength	 = 0;
};

damageImpulse_t DamageImpulse( idActor &target, idEntity *inflictor, idEntity *attacker, const idDict &definition,
							   const idVec3 &direction, int damage );
void DeathKnockback( idActor &target, const damageImpulse_t &impulse );

} // namespace jkx
