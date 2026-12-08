#include "../../Projectile.h"
#pragma once

class jkxBoltProjectile : public idProjectile {
public:
	CLASS_PROTOTYPE( jkxBoltProjectile );
	~jkxBoltProjectile( ) override;
	void Think( ) override;
	void RestartBlasterTrail( );
	void LocateBlasterImpact( idActor &actor, const trace_t &collision, const idVec3 &direction );
	int BlasterDamage( int damage, const idAnimator &animator, int joint ) const;
	void Explode( const trace_t *collision, bool showExplodeFX, idEntity *ignore, const char *sndExplode ) override;
	void Hide( ) override;
	void Present( ) override;
	static idVec3 TraceSetStart( idEntity &owner, const idVec3 &muzzle );
	void Launch( const idVec3 &start, const idVec3 &direction, const idVec3 &pushVelocity, float timeSinceFire,
				 float damagePower ) override;

private:
	static const int MAX_BOLT_LAYERS = 11;
	int				 impactQuarters	 = -1; // Set synchronously for each direct impact.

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
	void AltRadiusDamage( const idVec3 &origin, int startTime, float lastRadius );
	void FlightAlerts( const idVec3 &position );
};
