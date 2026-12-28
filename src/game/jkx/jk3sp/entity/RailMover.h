// Copyright (C) 2026 JKX
#pragma once

class jkxRailMover : public idMover {
public:
	CLASS_PROTOTYPE( jkxRailMover );
	void Spawn( );
	void Launch( const idVec3 &start, const idVec3 &velocity, int duration );

private:
	void Event_EndPass( );
};
