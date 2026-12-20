#pragma once

#include "BoltProjectile.h"

class jkxTurretBolt : public jkxBoltProjectile {
public:
	CLASS_PROTOTYPE( jkxTurretBolt );
	void Explode( const trace_t *collision, bool showExplodeFX, idEntity *ignore, const char *sndExplode ) override;
};
