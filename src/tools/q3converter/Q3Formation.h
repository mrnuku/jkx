// Copyright (C) 2026 JKX
#pragma once

#include "Q3EncounterGeometry.h"
#include "Q3Map.h"

namespace q3converter {
struct formationSlots_t {
	int				 leader = -1;
	int				 count	= 0;
	encounterFloor_t floor[ 3 ];
};

// Indexed by runner, never by targetname. A trigger may cover several rooms.
class encounterPlan_t {
public:
	bool Build( const bspView_t &bsp, const mapSettings_t &settings, mapReport_t &report );

	const formationSlots_t *Slots( int runner ) const {
		return runner >= 0 && runner < slots.Num( ) && slots[ runner ].count ? &slots[ runner ] : NULL;
	}

private:
	idList<formationSlots_t> slots;
};
}
