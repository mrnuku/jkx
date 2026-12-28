// Copyright (C) 2026 JKX
#pragma once

#include "../jk2mp/LimbFlight.h"

namespace jkx {
enum hitLoc_t : int;
}

class jkxSeveredLimb : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxSeveredLimb );

	struct pose_t {
		idList<idJointMat> joints;
		idVec3			   origin;
		idMat3			   axis;
		idVec3			   velocity;
		idVec3			   actorOrigin;
		int				   enemySpawnId = 0;
		idStr			   hiltModel;
		jointHandle_t	   hiltJoint = INVALID_JOINT;
		idVec3			   hiltOrigin;
		idMat3			   hiltAxis;
	};

	static bool RecordLocationDamage( idActor &actor, jkx::hitLoc_t location, int damage, bool realistic );
	static bool MapTraceSurfaces( const renderEntity_t &body, const idRenderModel &trace, int &mask );
	static void Capture( idActor &actor, pose_t &pose, bool severable = true );
	static void Detach( idActor &actor, const pose_t &pose );
	static void DetachSpeederFront( idActor &actor, const idVec3 &velocity );
	static void Detach( idActor &actor, const pose_t &pose, jkx::hitLoc_t location, const idVec3 &impact );
	static void CheckForDismembermentMP( idActor &actor, jkx::hitLoc_t location, const idVec3 &impact, int damage,
										 const idVec3 *saberMotion, bool lockFinisher = false );
	static void DismemberMP( idActor &actor, jkx::hitLoc_t region, const idVec3 *saberMotion = NULL );
	static jkxSeveredLimb *LaunchJK2MP( idActor &actor, jkx::hitLoc_t region, const idVec3 &point,
										const idVec3 &velocity, int seed );

	const jkx::limbFlight_t &FlightJK2MP( ) const {
		return flight;
	}

	static void DetachMP( idActor &actor, jkx::hitLoc_t location, const idVec3 &point, const idVec3 &velocity,
						  bool initial = false, const jkx::limbFlight_t *resume = NULL );
	static void Reattach( idActor &actor );
	static void CopyBodyMP( idAnimatedEntity &corpse, jkx::hitLoc_t location );
	static bool CanSever( idActor &actor, jkx::hitLoc_t location, const idVec3 &point, const idVec3 &travel,
						  const idVec3 &blade, bool realistic );
	void ThrowSP( const idVec3 &velocity, float yaw );
	void Think( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;
	bool Collide( const trace_t &collision, const idVec3 &velocity ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;

private:
	jkx::limbFlight_t flight;
	void LimbThinkJK2MP( );
	void LaunchSP( idActor &actor, const idBounds &bounds, const idVec3 &point, const idVec3 &velocity,
				   const idAngles &angles, const idAngles &spin );
	idAngles LimbAngles( ) const;
	void RunLimb( );
	trace_t				*limbContact = NULL;
	idPhysics_RigidBody	 body;
	idEntityPtr<idActor> wielder;
	idVec3				 modelOffset = vec3_origin;
};
