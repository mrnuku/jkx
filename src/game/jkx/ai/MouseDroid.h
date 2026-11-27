#pragma once

#include "GroundDroid.h"

class jkxMouseDroid : public jkxGroundDroid {
public:
	CLASS_PROTOTYPE( jkxMouseDroid );
	void Spawn( );
	void Think( ) override;

protected:
	void OnDeath( ) override;

private:
	void Event_Touch( idEntity *other, trace_t *trace );
};
