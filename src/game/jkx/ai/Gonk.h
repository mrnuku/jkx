#pragma once

#include "GroundDroid.h"

class jkxGonk : public jkxGroundDroid {
public:
	CLASS_PROTOTYPE( jkxGonk );

	void Spawn( );

protected:
	void OnDeath( ) override;

private:
	void Event_Charge( idEntity *activator );
};
