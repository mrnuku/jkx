#pragma once
#include "Motor.h"

namespace jkx {
inline bool UpdateMotorLoop( idEntity &actor, bool moving, const char *state = "motorPlaying",
							 const char *sound = "snd_motor" ) {
	// Both SDK sound edges are no-ops during command replay. Don't latch
	// a transition that the next real presentation must still deliver.
	if ( !gameLocal.isNewFrame ) {
		return false;
	}
	if ( moving && !gameLocal.isMultiplayer ) {
		moving = MotorAudibleSP( actor.GetGameTitle( ) == GAME_JK3, actor.IsHidden( ) );
	}
	if ( moving == actor.spawnArgs.GetBool( state ) ) {
		return false;
	}
	if ( moving ) {
		// Native playback returns false on dedicated servers and on listen
		// hosts in another instance, even after broadcasting the start.
		const bool	broadcast = gameLocal.isMultiplayer && gameLocal.isServer;
		const char *name	  = actor.spawnArgs.GetString( sound );
		if ( broadcast && ( !*name || !declManager->FindSound( name, false ) ) ) {
			return false;
		}
		if ( !MotorStarted( actor.StartSound( sound, SND_CHANNEL_BODY2, 0, broadcast, NULL ), broadcast ) ) {
			return false;
		}
	} else {
		actor.StopSound( SND_CHANNEL_BODY2, gameLocal.isMultiplayer );
	}
	actor.spawnArgs.SetBool( state, moving );
	return true;
}
}
