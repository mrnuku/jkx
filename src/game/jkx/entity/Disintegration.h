// Copyright (C) 2026 JKX
#pragma once

#include "Burn.h"

class jkxDisintegration {
public:
	jkxDisintegration( int time, const idVec3 &contact, int event = -1 );
	~jkxDisintegration( );
	void Draw( idAnimatedEntity &source, bool academy );
	bool GlowFrame( renderEntity_t &body, const idMaterial *shader );
	int			 start;
	const idVec3 contact;
	const int	 replicaEvent;

private:
	bool BuildFrame( renderEntity_t &body, const idVec3 &point, const idMaterial *burn, bool glowOnly );
	void AddSurface( const modelSurface_t &surface, const idMaterial *shader, bool shell );
	idRenderModel *pose	 = NULL;
	idRenderModel *frame = NULL;
	idVec3		   smokeJoint;
	bool		   hasSmokeJoint = false;
	idList<float>  distances;
	int			   smokeFrame = -1;
	idRandom	   random;
};
