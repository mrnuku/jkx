// Copyright (C) 2026 JKX
#pragma once

class idActor;

namespace jkx {
// Transient presentation only. Campaign contacts follow the skeleton,
// arena hits face the attacker until the strongest remaining pulse ends.
struct shieldShell_t {
	struct shieldHit_t {
		int	   time	 = -1;
		int	   joint = -1;
		idVec3 offset;
	};

	shieldHit_t shieldHits[ 2 ];
	int			shieldHandle = -1;
	int			shieldUntil	 = 0;
	idAngles	shieldAngles;

	void Free( );
	void Clear( );
	void AddHitSP( idActor &actor, const idVec3 &worldPoint, int joint );
	void PresentSP( idActor &actor );
	void SendMP( idActor &actor, int event, const idVec3 &direction, int absorbed, const int *life );
	void ReceiveMP( int index, int absorbed );
	void PresentMP( idActor &actor, int life, bool spectator );
};
} // namespace jkx
