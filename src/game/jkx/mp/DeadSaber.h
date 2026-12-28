// Copyright (C) 2026 JKX
#pragma once

#include "DeadSaberMotion.h"

// A detached, unlit missile. It no longer belongs to the player's
// prediction or inventory and must survive reuse of that client slot.
class jkxDeadSaber : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxDeadSaber );
	static jkxDeadSaber *MakeDeadSaber( idActor &actor, const idVec3 &position, const idVec3 &velocity,
										const idAngles &angles, bool recoverable = false );

	const idVec3 &Velocity( ) const {
		return motion.Velocity( );
	}
	void Spawn( );

	void Push( const idVec3 &caster, const idVec3 &forward ) {
		motion.Push( caster, forward );
	}
	void Think( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;
	void ClientPredictionThink( ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

private:
	void Event_Touch( idEntity *other, trace_t *trace );
	jkx::deadSaberMotion_t motion;
	idEntityPtr<idActor>   recoverer;
	int					   model = -1;
	int					   skin	 = -1;
};
