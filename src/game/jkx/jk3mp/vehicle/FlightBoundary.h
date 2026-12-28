// Copyright (C) 2026 JKX
#pragma once

#include "../../../Trigger.h"

class jkxFlightBoundary : public idTrigger {
public:
	CLASS_PROTOTYPE( jkxFlightBoundary );
	void Spawn( );
	void Think( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;
	void Refresh( );

private:
	int nextScan	= 0;
	int activeUntil = 0;
};
