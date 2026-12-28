// Copyright (C) 2026 JKX
#pragma once

#include "../../Projectile.h"

class jkxDeployedCharge : public idProjectile {
public:
	CLASS_PROTOTYPE( jkxDeployedCharge );
	~jkxDeployedCharge( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	bool Collide( const trace_t &collision, const idVec3 &velocity, bool &hitTeleporter ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	bool ApplyDeploymentSplash( );
	void ForcePushSP( );
	void Think( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	void Present( ) override;
	void Hide( ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;

	void Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, float timeSinceFire,
				 float damagePower ) override;
	static bool HasDetPacks( const idEntity *owner, const char *weaponName );
	static int DetonateDetPacks( idEntity *owner );
	static int FireDetPacks( idEntity *owner );
	static void RemoveDetPacks( idEntity &source );

	const idVec3 *DetPackBaseMP( ) const {
		if ( !arenaPack || !ActiveDeployment( ) ) {
			return NULL;
		}
		// charge_stick publishes the attachment point as the new trBase.
		return state == STUCK ? &GetPhysics( )->GetOrigin( ) : &trajectoryBase;
	}

private:
	static void LimitDeployments( idEntity *source, int role, jkxDeployedCharge *incoming );
	void MountHull( );
	void RunProjectilePhysics( ) override;
	// Contact result consumed within the same particle evaluation.
	enum class stickyContact_t {
		NONE,
		STOP,
		REBOUND
	};
	stickyContact_t stickyContact  = stickyContact_t::NONE;
	idVec3			stickyVelocity = vec3_origin;
	void RunObjectMP( );
	void RunDetPackMP( );
	void DetPackPainMP( );
	void DetPackBlowMP( );
	void RetireDetPackMP( );
	bool	 arenaPack	   = false;
	int		 detPackBlowAt = 0;
	idAngles throwAngles   = ang_zero;
	// Server trajectory state. Clients receive the particle pose and mount.
	idVec3 trajectoryBase = vec3_origin;
	int	   trajectoryTime = 0;
	int	   nextTrapThink  = 0;
	void TraceMount( ) const;
	bool ActiveDeployment( ) const;
	bool CheckProximity( );
	bool TraceLaserTrap( const idVec3 &start );
	void ClearBeam( );
	int		  armedAt	 = 0;
	idVec3	  beamEnd	 = vec3_origin;
	bool	  beamValid	 = false;
	qhandle_t beamHandle = -1;
};
