// Copyright (C) 2026 JKX
#pragma once
#include "../jk2mp/LimbFlight.h"

// A frozen cut pose is a client effect. Never allocate a server entity
// number on a network client or let cosmetic debris affect gameplay.
class jkxClientLimb : public rvClientModel {
public:
	CLASS_PROTOTYPE( jkxClientLimb );
	~jkxClientLimb( ) override;
	bool Launch( idActor &actor, idRenderModel &model, int mask, jointHandle_t pivot, const idVec3 &point,
				 const idVec3 &velocity, bool waist, const jkx::limbFlight_t *resume = NULL );
	void Think( ) override;

private:
	jkx::limbFlight_t flight;
	void RunExPhysJK3( idClip &clip );
	void BindSmoke( idActor &actor, jointHandle_t pivot, const idVec3 &center, const idVec3 &point, bool initial );
	const idDecl	   *smoke = NULL;
	idVec3				smokeOffset;
	idVec3				smokeDirection;
	int					smokeTime = 0;
	idBounds			bounds;
	int					arena = -1;
	idVec3				lastPosition;
	bool				academy		= false;
	int					nextStep	= 0;
	jkx::exPhysics_t	part		= { };
	float				gravityPull = 0.0f;
	int					expire		= 0;
	idList<idJointMat>	pose;
};
