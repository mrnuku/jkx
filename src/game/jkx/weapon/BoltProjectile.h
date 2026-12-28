// Copyright (C) 2026 JKX
#include "../../Projectile.h"
#pragma once
#include "../combat/HitRegion.h"
#include "WeaponIdentity.h"
#include "../common/weapon/Muzzle.h"

class jkxBoltProjectile : public idProjectile {
public:
	struct presentation_t {
		void Clear( );
		static const int MAX_BOLT_LAYERS = 11;

		struct boltLayer_t {
			const idMaterial *material = NULL;
			idVec3			  extent;
			idVec4			  color;
			bool			  sprite = false;
			qhandle_t		  handle = -1;
		};

		qhandle_t orb	   = -1;
		int		  orbFrame = -1;
		int		  orbRoll  = 0;
		int		  headFrame = -1;
		void DistortionOrbJK3MP( int number, const idVec3 &origin, const renderView_t *view );
		boltLayer_t layers[ MAX_BOLT_LAYERS ];
		int			layerCount	 = -1;
		const char *trailProfile = NULL;

		void ReadLayers( const char *name, int charge );
	};

	CLASS_PROTOTYPE( jkxBoltProjectile );
	~jkxBoltProjectile( ) override;
	void Think( ) override;
	static jkxBoltProjectile *IncomingSP( idActor &wielder, float yaw );
	void RestartBlasterTrail( );
	void BindMissileTrail( jkx::weapon_t weapon, bool alternate );
	void LocateBlasterImpact( idActor &actor, const trace_t &collision, const idVec3 &direction );

	jkx::hitLoc_t ImpactRegion( ) const {
		return impactRegion < 0 ? jkx::HL_NONE : static_cast<jkx::hitLoc_t>( impactRegion );
	}

	void ClearImpactRegion( ) {
		impactRegion = -1;
	}

	int BlasterDamage( int damage, const idAnimator &animator, int joint ) const;
	void Explode( const trace_t *collision, bool showExplodeFX, idEntity *ignore, const char *sndExplode ) override;
	void Hide( ) override;
	void Present( ) override;
	static void Present( presentation_t &visual, int entityNumber, const char *profile, int charge, bool blaster,
						 int age, const idVec3 &origin, const idVec3 &direction, int tailMsec = 0 );
	static idVec3 TraceSetStart( idEntity &owner, const idVec3 &muzzle, jkx::weapon_t weapon, bool alternate );
	static idVec3 TraceSetStartBounds( idEntity &owner, const idVec3 &muzzle, jkx::muzzleTrace_t trace,
									   const idBounds &box );
	void Launch( const idVec3 &start, const idVec3 &direction, const idVec3 &pushVelocity, float timeSinceFire,
				 float damagePower ) override;

private:
	int			   impactRegion = -1;
	presentation_t visual;
	void NoghriGasCloudThink( const idVec3 &origin, int startTime );
	void AltRadiusDamage( const idVec3 &origin, int startTime, float lastRadius );
	void FlightAlerts( const idVec3 &position );
};
