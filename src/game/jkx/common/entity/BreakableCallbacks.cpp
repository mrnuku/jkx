// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "BreakableCallbacks.h"

namespace jkx {

void BreakableBehavior( idEntity &model, const char *key ) {
	const char *callback = model.spawnArgs.GetString( key );
	if ( *callback ) {
		const function_t *function = FindTargetScript( callback, model );
		if ( function ) {
			RunTargetScript( function, &model, callback, model );
		}
	}
}

void BreakableTarget( idEntity &model, const char *key, idEntity *activator ) {
	const char *target = model.spawnArgs.GetString( key );
	if ( *target ) {
		model.ActivateNamedTargets( target, model.GetName( ), activator );
	}
}

void BreakablePainBehavior( idEntity &model ) {
	// SET_PAINSCRIPT NULL writes an explicit empty callback even on a
	// non-actor. Do not recover the original map binding after a clear.
	const char *key = model.spawnArgs.FindKey( "actor_pain_function" ) ? "actor_pain_function" : "pain_function";
	BreakableBehavior( model, key );
}

} // namespace jkx
