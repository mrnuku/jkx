#include "../../Projectile.h"
#pragma once

class jkxBoltProjectile : public idProjectile {
public:
	CLASS_PROTOTYPE( jkxBoltProjectile );
	~jkxBoltProjectile( ) override;
	void Think( ) override;
	void Explode( const trace_t *collision, bool showExplodeFX, idEntity *ignore, const char *sndExplode ) override;
	void Hide( ) override;
	void Present( ) override;
	void Launch( const idVec3 &start, const idVec3 &direction, const idVec3 &pushVelocity, float timeSinceFire,
				 float damagePower ) override;

private:
	static const int MAX_BOLT_LAYERS = 8;

	struct boltLayer_t {
		const idMaterial *material = NULL;
		idVec3			  extent;
		idVec4			  color;
		bool			  sprite = false;
		qhandle_t		  handle = -1;
	};

	boltLayer_t layers[ MAX_BOLT_LAYERS ];
	int			layerCount = -1;

	void ReadLayers( );
	void FreeLayers( );
	void FlightAlerts( const idVec3 &position );
};
