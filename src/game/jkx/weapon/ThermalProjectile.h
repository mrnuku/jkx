#pragma once

#include "../../Projectile.h"

class jkxThermalProjectile : public idProjectile {
public:
	CLASS_PROTOTYPE( jkxThermalProjectile );
	void Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, float timeSinceFire,
				 float damagePower ) override;
	bool Collide( const trace_t &collision, const idVec3 &velocity, bool &hitTeleporter ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Explode( const trace_t *collision, bool showExplodeFX, idEntity *ignore, const char *sndExplode ) override;

private:
	void ThermalThink( );
};
