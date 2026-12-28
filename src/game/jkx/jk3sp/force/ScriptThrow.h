// Copyright (C) 2026 JKX
#pragma once
#include "../../force/Powers.h"
#include "ThrowRequest.h"

namespace jkx {
void InterruptForceSaberSP( idActor &actor );
bool AllowThrowPoseSP( idActor &actor, bool pull, int rank );
int GatherThrowSP( idActor &caster, bool pull, int rank, bool fake, idEntity *aimed, const idVec3 &forward,
				   idList<idEntityPtr<idEntity>> &receivers );
bool ApplyThrowObjectSP( idActor &caster, idEntity &entity, bool pull, int rank, const idVec3 &forward );
idEntity *AimThrowSP( idActor &caster, const idVec3 &eye, const idVec3 &forward, float range );

inline bool ForcedThrowJK3( const idActor &caster, bool pull ) {
	return AcademyForce( caster ) && caster.spawnArgs.GetBool( ThrowRequestKey( pull ) );
}

} // namespace jkx
