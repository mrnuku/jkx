// Copyright (C) 2026 JKX
#pragma once
#include "ForceLoadout.h"

namespace jkx {

constexpr int EnhancementCostMP( int power, int rank ) {
	if ( rank < 1 || rank > 3 ) {
		return 0;
	}
	if ( power == forceLoadout_t::Rage ) {
		return 50;
	}
	if ( power == forceLoadout_t::Protect || power == forceLoadout_t::Absorb ) {
		return rank == 1 ? 50 : rank == 2 ? 25 : 10;
	}
	return 0;
}

struct enhancementMP_t {
	int rageUntil		 = 0;
	int protectUntil	 = 0;
	int absorbUntil		 = 0;
	int rageRecovery	 = 0;
	int noLightningTime	 = 0;
	int rageDrainTime	 = 0;
	int protectDrainTime = 0;
	int absorbDrainTime	 = 0;
	int dodgeAnim		 = 0;
	int	 pushEffectTime	  = 0;
	bool getupPush		  = false;
	bool pullEffect		  = false;
	int dodgeUntil		 = 0;

	constexpr int Active( ) const {
		return rageUntil	  ? forceLoadout_t::Rage
			   : protectUntil ? forceLoadout_t::Protect
			   : absorbUntil  ? forceLoadout_t::Absorb
							  : 0;
	}

	constexpr void Stop( int now ) {
		if ( rageUntil ) {
			rageRecovery = now + 10000;
		}
		rageUntil	 = 0;
		protectUntil = 0;
		absorbUntil	 = 0;
	}

	constexpr bool Toggle( int power, int rank, int now, int health, int &energy, int cancel, bool allowed ) {
		if ( health <= 0 ) {
			return false;
		}
		// An active power can be cancelled even without enough reserve
		// to cast it again. Speed and Seeing share this deadline too.
		if ( power && Active( ) == power ) {
			if ( now <= cancel ) {
				return false;
			}
			Stop( now );
			return true;
		}
		const int cost = EnhancementCostMP( power, rank );
		if ( !allowed || !cost || energy < cost ||
			 ( power == forceLoadout_t::Rage && ( health < 10 || rageRecovery >= now ) ) ) {
			return false;
		}
		// Mutually exclusive. Failed attempts must preserve the old power.
		Stop( now );
		energy -= cost;
		if ( power == forceLoadout_t::Rage ) {
			rageUntil = now + 2000 + rank * 6000;
		} else if ( power == forceLoadout_t::Protect ) {
			protectUntil	 = now + 20000;
			protectDrainTime = 0;
		} else {
			absorbUntil		= now + 20000;
			absorbDrainTime = 0;
		}
		return true;
	}

	constexpr void Update( bool academy, int rank, int now, bool allowed, int &energy, int &health ) {
		if ( !Active( ) ) {
			return;
		}
		const int until = rageUntil ? rageUntil : protectUntil ? protectUntil : absorbUntil;
		if ( !allowed || rank < 1 || rank > 3 || health <= 0 || until < now ) {
			Stop( now );
			return;
		}
		if ( rageUntil ) {
			if ( rageDrainTime < now ) {
				rageDrainTime = now + 150 * rank;
				health -= 2;
				// Landing exactly on one health keeps Rage for one more tick.
				if ( health < 1 ) {
					health = 1;
					Stop( now );
				}
			}
			return;
		}
		int &deadline = protectUntil ? protectDrainTime : absorbDrainTime;
		if ( deadline < now ) {
			// Only Academy halves the sustained cost of Absorb.
			deadline = now + ( academy && absorbUntil ? 600 : 300 );
			if ( energy > 0 ) {
				--energy;
			}
			if ( energy < 1 ) {
				Stop( now );
			}
		}
	}
};

} // namespace jkx
