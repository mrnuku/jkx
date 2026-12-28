// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/GroundDroid.h"

class jkxGonk : public jkxGroundDroid {
public:
	CLASS_PROTOTYPE( jkxGonk );

	void Spawn( );

protected:
	void OnDeath( ) override;

private:
	void Event_Use( idEntity *activator );
	void TransferCharge( idPlayer &player );
};
