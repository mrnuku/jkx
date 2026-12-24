#pragma once
#include "Motor.h"

namespace jkx {
inline bool UpdateMotorLoop( idEntity &actor, bool moving, const char *state = "motorPlaying",
							 const char *sound = "snd_motor" ) {
	if ( moving == actor.spawnArgs.GetBool( state ) ) {
		return false;
	}
	if ( moving ) {
		if ( !actor.StartSound( sound, SND_CHANNEL_BODY2, 0, gameLocal.isMultiplayer, NULL ) ) {
			return false;
		}
	} else {
		actor.StopSound( SND_CHANNEL_BODY2, gameLocal.isMultiplayer );
	}
	actor.spawnArgs.SetBool( state, moving );
	return true;
}
}
