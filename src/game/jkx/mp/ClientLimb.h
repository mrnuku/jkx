#pragma once
#include "../entity/LimbMotion.h"

// A frozen cut pose is a client effect. Never allocate a server entity
// number on a network client or let cosmetic debris affect gameplay.
class jkxClientLimb : public rvClientModel {
public:
	CLASS_PROTOTYPE( jkxClientLimb );
	~jkxClientLimb( ) override;
	bool Launch( idActor &actor, idRenderModel &model, int mask, jointHandle_t pivot, const idVec3 &point,
				 const idVec3 &velocity, bool waist );
	void Think( ) override;

private:
	void RunObjectJK2( idClip &clip );
	void RunExPhysJK3( idClip &clip );
	void RestJK2( const idMat3 &axis );
	idBounds			bounds;
	int					arena = -1;
	idVec3				trajectoryBase;
	idVec3				lastPosition;
	int					trajectoryTime = 0;
	bool				settled		   = false;
	bool				academy		= false;
	int					nextStep	= 0;
	jkx::exPhysics_t	part		= { };
	float				gravityPull = 0.0f;
	int					bounces		= 0;
	int					expire		= 0;
	idAngles			launchAngles;
	idAngles			spin;
	int					launchTime = 0;
	idList<idJointMat>	pose;
};
