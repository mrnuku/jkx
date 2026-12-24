#pragma once

#include "Burn.h"

class jkxDisintegration {
public:
	jkxDisintegration( int time, const idVec3 &contact );
	~jkxDisintegration( );
	void Draw( idAnimatedEntity &source, bool academy );
	int start;

private:
	void AddSurface( const modelSurface_t &surface, int elapsed, const idMaterial *shader, bool shell );
	idRenderModel *pose	 = NULL;
	idRenderModel *frame = NULL;
	idVec3		   point;
	int			   smokeFrame = -1;
	idRandom	   random;
};
