// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
void SpawnBeamEmitter( idEntity &source, const idVec3 &floorPos );
}

class jkxTeleportEmitter : public rvClientEntity {
public:
	CLASS_PROTOTYPE( jkxTeleportEmitter );
	void Launch( idEntity &source );
	void Think( ) override;

private:
	void DrawTrail( idEntity &source, idVec3 origin );
	void EmitLight( idEntity &source, const idVec3 &origin );

	idEntityPtr<idEntity> emitterSource;
	int					  sourceInstance;
	idRandom			  random;
	int					  startTime;
	int					  lastTime;
	int					  trailTime;
	bool				  outcast;
};
