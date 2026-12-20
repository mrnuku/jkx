#pragma once

#include "Q3Entities.h"
#include "Q3Roff.h"

namespace q3converter {
enum flybyKind_t {
	FLYBY_NONE,
	FLYBY_FIGHTER,
	FLYBY_BOMBER
};

inline flybyKind_t FlybyKind( const entityView_t &entities, int i, bool academy ) {
	const entityString_t *type = entities.Find( i, "classname" );
	if ( !type || !entities.Equal( *type, "misc_model_breakable" ) ) {
		return FLYBY_NONE;
	}
	// Neither static displays, detention models nor func_train model2
	// attachments enter SP_misc_model_breakable's ship dispatch.
	const entityString_t *model = entities.Find( i, "model" );
	if ( model && entities.Equal( *model, "models/map_objects/ships/tie_fighter.md3" ) ) {
		return FLYBY_FIGHTER;
	}
	return academy && model && entities.Equal( *model, "models/map_objects/ships/tie_bomber.md3" ) ? FLYBY_BOMBER
																								   : FLYBY_NONE;
}

inline bool FlightReceiver( const entityView_t &entities, int i, bool academy, flybyKind_t kind,
							const flightBinding_t &flight ) {
	const entityString_t *alias = entities.Find( i, "script_targetname" );
	return alias && kind != FLYBY_NONE && academy == flight.academy && ( kind == FLYBY_BOMBER ) == flight.bomber &&
		   entities.Equal( *alias, flight.alias );
}
}
