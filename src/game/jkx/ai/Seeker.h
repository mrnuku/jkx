// Copyright (C) 2026 JKX
#pragma once

#include "SeekerPolicy.h"

namespace jkx {
// DeathFX uses currentOrigin, without the height shift of the larger droids.
inline void SeekerDeath( const idDict &args, const idVec3 &origin ) {
	gameLocal.PlayEffect( args, "fx_seeker_death", origin, idVec3( 0, 0, 1 ).ToMat3( ), false, vec3_origin,
						  gameLocal.isMultiplayer );
}

bool SeekerVisible( idEntity &self, idActor &target );
idActor *AcquireSeekerEnemy( idEntity &self );
void StrafeSeeker( idEntity &self, idActor *target, const idMat3 &view, idVec3 &velocity );
void MaintainSeekerHeight( idEntity &self, idActor *target, idVec3 &velocity );
bool FireSeeker( idEntity &self, idActor &target, idEntity *credit );
idVec3 SeekerOrbitVelocity( const idVec3 &direction, float phase );
bool SeekerPathToGoal( idAAS *aas, const idVec3 &origin, idVec3 &goal );
}
