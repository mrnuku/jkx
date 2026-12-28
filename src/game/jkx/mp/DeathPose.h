// Copyright (C) 2026 JKX
#pragma once

#include "../combat/DeathPose.h"

namespace jkx {
// Reliable events and health snapshots can arrive in either order. The
// entity spawn id protects the client slot, the life guards its respawns.
struct deathPose_t {
	int	 life	  = 0;
	int number = 0;
	int	 time	  = 0;
	bool consumed = false;

	constexpr void Queue( int currentLife, int eventLife, int pose, int eventTime ) {
		if ( eventLife >= currentLife && eventLife > life && pose > 0 && pose <= lastDeathPose ) {
			life	 = eventLife;
			number = pose;
			time	 = eventTime;
			consumed = false;
		}
	}

	constexpr void Initial( int currentLife, int eventLife, int pose, int sent, int start ) {
		if ( start >= 0 && start <= sent ) {
			Queue( currentLife, eventLife, pose, start );
		}
	}

	constexpr int Consume( int currentLife, bool dead ) {
		if ( currentLife != life || !dead || consumed || !number ) {
			return 0;
		}
		consumed = true;
		return number;
	}
};

struct limbEventMP_t {
	int		 life	  = 0;
	hitLoc_t region	  = HL_NONE;
	bool	 consumed = false;

	constexpr bool Queue( int currentLife, int eventLife, int location ) {
		if ( eventLife < currentLife || eventLife <= life || location <= HL_NONE || location > HL_HEAD ) {
			return false;
		}
		life	 = eventLife;
		region	 = static_cast<hitLoc_t>( location );
		consumed = false;
		return true;
	}

	constexpr bool Consume( int currentLife, bool dead ) {
		if ( currentLife != life || !dead || consumed || region == HL_NONE ) {
			return false;
		}
		consumed = true;
		return true;
	}
};
} // namespace jkx
