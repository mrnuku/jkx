#pragma once

class jkxSeveredHand : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxSeveredHand );

	struct pose_t {
		idList<idJointMat> joints;
		idVec3			   origin;
		idMat3			   axis;
		idVec3			   velocity;
		idVec3			   actorOrigin;
		idStr			   hiltModel;
		jointHandle_t	   hiltJoint = INVALID_JOINT;
		idVec3			   hiltOrigin;
		idMat3			   hiltAxis;
	};

	static void Capture( idActor &actor, pose_t &pose );
	static void Detach( idActor &actor, const pose_t &pose );
	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;

private:
	idPhysics_RigidBody	 body;
	idEntityPtr<idActor> wielder;
	idVec3				 modelOffset = vec3_origin;
};
