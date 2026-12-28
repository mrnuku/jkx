// Copyright (C) 2026 JKX
#pragma once

#include "../../OutcastRandom.h"

namespace jkx {
// Boba_FlyStop in both Academy modes and RT_FlyStop in the campaign.
// Command ownership, sounds and bolted effects remain with each caller.
inline void StopJetTimersJK3( idActor &actor ) {
	idDict &args = actor.spawnArgs;
	actor.GetPhysics( )->SetGravity( gameLocal.GetGravity( ) );
	args.Delete( "custom_gravity" );
	args.Delete( "target_gravity" );
	args.Delete( "jetPackTime" );
	args.SetInt( "count", 0 ); // Seeker shot count
	args.SetInt( "jetRecharge", gameLocal.time + 1000 + jk2::RandomInteger( gameLocal.random, 4001 ) );
	args.SetInt( "jumpChaseDebounce", gameLocal.time + 500 + jk2::RandomInteger( gameLocal.random, 1501 ) );
}
}
