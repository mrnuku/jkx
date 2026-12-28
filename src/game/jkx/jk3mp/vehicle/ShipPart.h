// Copyright (C) 2026 JKX
#pragma once

// A detached emitter belongs to the viewer. Its source may vanish long
// before the model or the last smoke puff does.
class jkxShipPart : public rvClientModel {
public:
	CLASS_PROTOTYPE( jkxShipPart );
	static void Launch( const idEntity &ship, const char *key, const idVec3 &position, const idVec3 &forward, int bit );
	void Think( ) override;

private:
	idVec3	 origin;
	idVec3	 trail;
	idAngles angles;
	idAngles spin;
	int		 startTime = 0;
	int		 trailTime = 0;
	int		 duration  = 0;
	int		 arena	   = -1;
	float	 density   = 0;
};
